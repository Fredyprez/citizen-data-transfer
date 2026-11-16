
---
## You

If I wanted to implement asynchronous reads to improve the transfer speed, what about the project would fundamentally change and what steps would i need to take for implementation

---
## Claude

I checked how the read path works now and what the vendored TinyUSB supports. Here's the picture.

## The short version

**Async reads alone will not make transfers faster.** They change *who waits*, not *how long*. The speed gain comes from **read-ahead**: fetching the next chunk from the flash drive while the current chunk is still going to the phone. Async is what makes read-ahead possible.

Rough numbers from your measurements:
- **Drive alone:** about 0.5 ms per 16 KB (32.9 MB/s).
- **End to end now:** about 1.4 ms per 16 KB (11.7 MB/s). So the phone side takes roughly 0.9 ms per chunk, and the two run one after the other.
- **With read-ahead:** the two overlap, so each chunk costs about the slower of the two, roughly 0.9 ms. That's around **16–18 MB/s**, not 32. To go higher after that, you'd have to make the phone side faster.

## What fundamentally changes

**1. Control flow: from "wait inside the callback" to "start it, finish it later".**
Today, [msc_read_cb](src/device_side.cpp#L60) runs inside `tud_task()` and spins on `yield()` until the drive read finishes. That spin is why the Teensy 4 port has separate re-entry guards for the device and host tasks. With async:
- `msc_read_cb` starts `tuh_msc_read10()` and returns `TUD_MSC_RET_ASYNC` (-2) right away.
- `pt_read_done_cb` (the host side) calls `tud_msc_async_io_done(bytes_or_-1, false)`.
- TinyUSB then sends the data to the phone.

Nothing waits inside a callback anymore. Your library already supports this: `TUD_MSC_RET_ASYNC` is in `msc_device.h:55`, and `Adafruit_USBD_MSC.cpp:261` passes the return value straight through. **No library patch is needed.**

**2. Buffer ownership lasts across function returns.**
TinyUSB's 16 KB buffer now stays "lent out" after `msc_read_cb` returns. That brings two rules:
- **Every started read must end in exactly one `tud_msc_async_io_done()` call**, including on unplug, withdraw and timeout. Otherwise the MSC driver's `pending_io` flag stays set and the phone hangs forever.
- **Timeouts become dangerous.** If you fail a read on timeout while the drive's DMA is still running, a late DMA can write into the buffer while TinyUSB is reusing it for the next command. Unplug is safe because the EHCI queue gets torn down. A timeout without an unplug needs care. The simplest fix is to only report the error once the host side has actually given up on the transfer.

**3. With read-ahead, the bridge is no longer zero-copy.**
The drive reads into buffers you own, and you `memcpy` 16 KB into TinyUSB's buffer. At 600 MHz that takes about 10–20 µs, which doesn't matter. What it adds:
- Buffers you manage, and a cache that can hold the wrong data. It must be cleared on withdraw, on reconnect and on drive change.
- Reads of sectors the phone never asked for. For a read-only bridge that's harmless, but your evidence documentation should say so.

**4. Host MSC becomes a resource that several parts of the code compete for.**
`tuh_msc` runs one command at a time. The prefetch, the phone's reads, the identify/partition reads in [host_side.cpp](src/host_side.cpp), and the speed test all share that single slot. A prefetch can't be cancelled, so a non-sequential phone read has to wait for it to finish.

## Implementation steps

**Phase 1: async with no read-ahead.** This is a refactor and should give the same speed.
1. In `msc_read_cb`: return -1 if `!s_pt_ready`. If `tuh_msc_read10()` is refused because the host is busy, return `TUD_MSC_RET_BUSY` (0), and TinyUSB will call the callback again later. Otherwise record the start time, set a "read pending" flag and return `TUD_MSC_RET_ASYNC`. Both `while`/`yield()` loops go away.
2. In `pt_read_done_cb`: clear the pending flag, update `s_last_io_ms`, and call `tud_msc_async_io_done(ok ? bufsize : -1, false)`. You'll need to save `bufsize` when the read starts.
3. In `passthrough_withdraw()` and `tuh_msc_umount_cb`: if a read is pending, call `tud_msc_async_io_done(-1, false)`.
4. Move the 5 s timeout check into `loop()`, keeping point 2 above in mind.
5. Test on hardware: the phone still mounts and copies, the speed is unchanged, and unplugging during a copy recovers cleanly.

**Phase 2: read-ahead.**
1. Add two 16 KB buffers, `aligned(32)`, in DTCM like `s_sector`, so you don't need cache maintenance. Each buffer records its `lba`, `blocks` and a state: empty, in-flight, ready or error.
2. In `msc_read_cb(lba, buf, size)`:
   - **Ready hit:** `memcpy`, then return `size` right away. Start the prefetch of `lba + blocks`.
   - **In-flight hit:** save `buf` and return `ASYNC`. The done callback copies the data and calls `async_io_done`, then starts the next prefetch.
   - **Miss:** if the host is idle, read and return `ASYNC`. If it's busy with a prefetch you no longer need, return `BUSY` until it finishes.
3. Keep prefetches within `block_count`, and don't prefetch while `s_bench.active` or before the identify reads are done.
4. Clear the buffers in `passthrough_present` and `passthrough_withdraw`.

**Phase 3: measure.**
Add hit/miss counters to the 5 s status line, behind your diagnostics flag if you add one. Time a large file copy and compare it with 11.7 MB/s. A high miss rate means the phone isn't reading in order, and read-ahead won't help much.

Log each phase in CHANGELOG.md. I haven't changed any files. If you'd like to make these changes by hand like the earlier refactor, I can check each step as you go.

---
## You

outline exactly what to change

---
## Claude

Here are the exact edits. Every change is in [src/device_side.cpp](src/device_side.cpp), plus one CHANGELOG entry. Do Phase 1, build it and test it on hardware, then do Phase 2. Phase 2 is where the speed gain comes from.

**My earlier estimate was too low.** The CHANGELOG shows you're already at 16.6 MB/s, not 11.7. That works out to about 1.0 ms per 16 KB: about 0.5 ms for the drive read plus about 0.5 ms to send it to the phone. Running those two at the same time could bring you to roughly **20–30 MB/s**, with the drive's 32.9 MB/s as the ceiling.

I checked a few things in the library code that this plan relies on:
- The host MSC driver marks itself idle *before* it calls your completion callback, so you can start the next drive read from inside that callback (`inquiry_cb` already does this).
- Returning `TUD_MSC_RET_BUSY` (0) makes TinyUSB call `msc_read_cb` again later with the same arguments.
- The Adafruit wrapper passes your return value straight through.

---

## Phase 1: async read (same speed, new structure)

### 1a. Replace everything from `volatile bool s_pt_ready` down to the end of `msc_read_cb` ([device_side.cpp:45-83](src/device_side.cpp#L45-L83))

This removes `s_rd_done`, `s_rd_ok` and `kPassthroughTimeoutMs`, along with both `while`/`yield()` loops.

```cpp
volatile bool s_pt_ready = false; // drive identified and presented
static volatile bool s_rd_pending = false; // phone read waiting on the drive
static uint32_t s_rd_bytes = 0;            // size of that read

static bool pt_read_done_cb(uint8_t dev_addr,
                            const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (!s_rd_pending) {
    return true; // already failed by passthrough_withdraw()
  }
  s_rd_pending = false;
  s_last_io_ms = millis();
  tud_msc_async_io_done(
      cb_data->csw->status == 0 ? (int32_t)s_rd_bytes : -1, false);
  return true;
}

// Runs inside tud_task(). Starts the drive read and returns at once;
// pt_read_done_cb() (inside tuh_task()) tells TinyUSB when the data is in
// the buffer, and TinyUSB then sends it to the phone.
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  if (!s_pt_ready) {
    return -1;
  }
  s_rd_bytes = bufsize;
  s_rd_pending = true;
  // Host MSC handles one command at a time; if it's busy (e.g. the drive
  // was just identified, or a speed test is running), TinyUSB calls back
  // later with the same request
  if (!tuh_msc_read10(s_drive_addr, 0, buffer, lba, (uint16_t)(bufsize / 512),
                      pt_read_done_cb, 0)) {
    s_rd_pending = false;
    return TUD_MSC_RET_BUSY;
  }
  return TUD_MSC_RET_ASYNC;
}
```

### 1b. In `passthrough_withdraw()`, add this right after `usb_msc.setUnitReady(false);`

```cpp
  // Drive gone mid-read: fail that read, or TinyUSB waits on it forever
  if (s_rd_pending) {
    s_rd_pending = false;
    tud_msc_async_io_done(-1, false);
  }
```

`tuh_msc_umount_cb` already calls `passthrough_withdraw()`, so unplugging is covered.

### Behavior changes in Phase 1

- **The 5 s timeout is gone, on purpose.** Once a drive read has started, it can't be cancelled (`tuh_edpt_abort_xfer` only works on transfers that haven't started yet). If you failed the phone's read while the drive's DMA was still running, the late data could land in TinyUSB's buffer during the *next* command.
  - The old code had the same hidden risk.
  - Now a drive that hangs is handled by the phone's own timeout and bus reset. A bus reset clears TinyUSB's pending flag, and the stale `tud_msc_async_io_done` that comes later is ignored.
- **Phone reads during the speed test now wait instead of failing.** The `b` comment in [config.h](src/config.h) says phone reads "may fail while it runs". That's still true if the test takes longer than the phone's timeout.

### Test Phase 1
- Both envs build.
- The iPhone mounts and copies.
- The Windows copy speed is about the same as before (16.6 MB/s).
- Unplugging the drive in the middle of a copy recovers, and the drive shows up again when you plug it back in.

---

## Phase 2: read-ahead (the speed gain)

Only one buffer is needed. The host side can only run one read at a time anyway, and a ready buffer is copied out right away, so it's free again immediately.

### 2a. Add this include at the top of device_side.cpp

```cpp
#include "speed_test.h"
```

This gives access to `s_bench`, so read-ahead can stay out of the speed test's way.

### 2b. Replace the Phase 1 block from 1a with this

```cpp
volatile bool s_pt_ready = false; // drive identified and presented
static uint32_t s_block_count = 0;

// Read-ahead buffer: while TinyUSB sends one piece to the phone, the next
// piece is read from the drive into here. Default placement is DTCM
// (uncached), so no cache maintenance is needed.
static constexpr uint16_t kAheadBlocks = CFG_TUD_MSC_EP_BUFSIZE / 512;
static uint8_t s_ahead[CFG_TUD_MSC_EP_BUFSIZE] __attribute__((aligned(32)));
enum : uint8_t { kAheadEmpty, kAheadFilling, kAheadReady };
static volatile uint8_t s_ahead_state = kAheadEmpty;
static uint32_t s_ahead_lba = 0;
static uint16_t s_ahead_blocks = 0;

// Phone read waiting for the fill in progress
static volatile bool s_rd_pending = false;
static void *s_rd_buf = nullptr;
static uint32_t s_rd_lba = 0;
static uint16_t s_rd_blocks = 0;

static bool ahead_has(uint32_t lba, uint16_t blocks) {
  return lba >= s_ahead_lba && lba + blocks <= s_ahead_lba + s_ahead_blocks;
}

static void ahead_copy(void *dst, uint32_t lba, uint16_t blocks) {
  memcpy(dst, s_ahead + (lba - s_ahead_lba) * 512, (uint32_t)blocks * 512);
}

static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data);

// Start filling s_ahead from lba; false if the host is busy or past the end
static bool ahead_start(uint32_t lba) {
  if (lba >= s_block_count) {
    return false;
  }
  uint32_t const left = s_block_count - lba;
  uint16_t const blocks = left < kAheadBlocks ? (uint16_t)left : kAheadBlocks;
  if (!tuh_msc_read10(s_drive_addr, 0, s_ahead, lba, blocks, ahead_done_cb,
                      0)) {
    return false;
  }
  s_ahead_lba = lba;
  s_ahead_blocks = blocks;
  s_ahead_state = kAheadFilling;
  return true;
}

// The phone took these blocks; once it has taken the end of the buffer,
// start reading the next piece
static void ahead_taken(uint32_t lba, uint16_t blocks) {
  s_last_io_ms = millis();
  if (lba + blocks == s_ahead_lba + s_ahead_blocks) {
    s_ahead_state = kAheadEmpty;
    if (!s_bench.active) {
      ahead_start(lba + blocks);
    }
  }
}

static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (s_ahead_state != kAheadFilling) {
    return true; // dropped by passthrough_withdraw()
  }
  bool const ok = (cb_data->csw->status == 0);
  s_ahead_state = ok ? kAheadReady : kAheadEmpty;
  if (s_rd_pending) {
    s_rd_pending = false;
    int32_t result = -1;
    if (ok && ahead_has(s_rd_lba, s_rd_blocks)) {
      ahead_copy(s_rd_buf, s_rd_lba, s_rd_blocks);
      result = (int32_t)s_rd_blocks * 512;
      ahead_taken(s_rd_lba, s_rd_blocks);
    }
    tud_msc_async_io_done(result, false);
  }
  return true;
}

// Runs inside tud_task(). Never waits: answers from the read-ahead buffer,
// or returns ASYNC (ahead_done_cb() finishes it) or BUSY (TinyUSB calls
// back later with the same request).
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  if (!s_pt_ready) {
    return -1;
  }
  uint16_t const blocks = (uint16_t)(bufsize / 512);

  // Already read ahead: copy it and answer now
  if (s_ahead_state == kAheadReady && ahead_has(lba, blocks)) {
    ahead_copy(buffer, lba, blocks);
    ahead_taken(lba, blocks);
    return (int32_t)bufsize;
  }
  // Not being read now: read it, unless the drive is busy with something
  // else (a fill the phone didn't want, the speed test, the identify reads)
  if (!(s_ahead_state == kAheadFilling && ahead_has(lba, blocks))) {
    if (s_ahead_state == kAheadFilling || !ahead_start(lba)) {
      return TUD_MSC_RET_BUSY;
    }
  }
  s_rd_buf = buffer;
  s_rd_lba = lba;
  s_rd_blocks = blocks;
  s_rd_pending = true;
  return TUD_MSC_RET_ASYNC;
}
```

### 2c. In `passthrough_present()`, add this right before `s_pt_ready = true;`

```cpp
  s_block_count = block_count;
  s_ahead_state = kAheadEmpty;
```

### 2d. In `passthrough_withdraw()`, add one line above the Phase 1 `if (s_rd_pending)` block

```cpp
  s_ahead_state = kAheadEmpty;
```

### Known side effects to keep in mind
- **Extra RAM:** 16 KB more in DTCM. Check the RAM numbers in the build output.
- **Speed test can fail to start:** if a prefetch is in flight, the speed test's first read can be refused. Press `b` again, or run it while the phone is idle.
- **Partition log can be skipped:** `host_side.cpp` ignores the return value of its partition-sector read. If a phone read grabs the drive first, the "filesystem:" log line can be missing. This is unlikely, because the phone only connects after the 50 ms reconnect.
- **Extra drive reads:** the drive gets read up to 16 KB past what the phone asked for. Nothing is ever written. Mention it in the evidence-handling notes.

### Test Phase 2
- Same checks as Phase 1, plus:
  - Copy a large file (over 100 MB) on Windows and compare against 16.6 MB/s.
  - Copy the file back to the PC, or diff it against the original, to confirm it matches byte for byte.
  - Unplug the drive in the middle of a copy.
  - Run `b` while the phone is idle.

---

## CHANGELOG.md entry (one per phase)

```markdown
## 2026-10-28

- `device_side.cpp`: passthrough read is now asynchronous
  (`TUD_MSC_RET_ASYNC` / `tud_msc_async_io_done`); `msc_read_cb` no longer
  waits inside `tud_task()`. Host busy → `TUD_MSC_RET_BUSY` (TinyUSB retries).
  Removed the 5 s passthrough timeout (a started drive read can't be
  cancelled). Not yet tested on hardware.
- `device_side.cpp`: 16 KB read-ahead buffer; the next piece is read from the
  drive while the current one goes to the phone. Not yet tested on hardware.
```

I haven't edited any source files, only my notes on the project. Also, `lib/` isn't in the project folder anymore, so extract `lib.zip` into `lib/` again before you build. Send me each phase once it's done and I'll check it before you flash it.

---
## You

go over the code additions and changes. ensure they are efficient and easily readable to a onlooker with limited code experience

---
## Claude

I reviewed the code I proposed, made it simpler and easier to read, and checked that it builds. You haven't applied either phase yet, so these revised versions replace what I gave you last time.

**Build check:** I applied both phases to scratch copies of the project. Both envs build with no warnings or errors, and the files keep CRLF line endings and the 80-column width. Phase 2 uses exactly 16,384 bytes more RAM (59,616 → 76,000 bytes of variables in RAM1), which is the read-ahead buffer and nothing else. It has not been tested on hardware.

## What I changed from the draft

**Speed and efficiency**
- **Dropped `volatile` on the new variables.** All of this code runs from `yield()`, never from an interrupt, so `volatile` only stopped the compiler from optimizing. `s_pt_ready` keeps it because it's existing code.
- **The next drive read starts before TinyUSB is told to send the current piece.** This gives the most overlap between the drive side and the phone side, which is where the speed gain comes from.
- **Removed duplicated and dead code.** The copy → record activity → start next read sequence was in two places; it's now one function, `copy_to_phone()`. I also removed a check that could never fail.
- **One `memcpy` per piece is the minimum.** TinyUSB has only one buffer, so the read-ahead data has to be copied into it once. 16 KB takes microseconds against a drive read of about 0.5 ms.

**Readability**
- **Clearer names:**
  - `s_rd_pending` → `s_waiting`
  - `s_rd_buf`/`lba`/`blocks` → `s_wait_buf`/`s_wait_lba`/`s_wait_blocks`
  - `ahead_taken` + `ahead_copy` → `copy_to_phone`
  - The unnamed enum is now `AheadState`, with a one-line comment on each state.
- **`msc_read_cb` is now flat.** The nested double-negative `if (!(A && B)) { if (A || !start) … }` is now three plain `if`s, matched one-to-one to a four-line comment table above the function.
- **Every callback comment starts with "Phone side" or "Drive side",** so a reader doesn't need to know what `tud_task`/`tuh_task` mean.
- **Phase 2 updates the section header comment,** since "straight into TinyUSB's device buffer (no copy)" is no longer true.
- **The `512` literal is kept** to match the existing code, which already supports only 512-byte blocks.

## Ready-made files

Rather than retyping, you can compare these against your file or copy them. They're full `device_side.cpp` files with every edit applied:
- **Phase 1:** `C:\Users\samue\AppData\Local\Temp\claude\c--Users-samue-Downloads-citizen-data-transfer-tinyusb-teensy4\f74fcb54-831a-4066-b75c-ad119023d812\scratchpad\p1\src\device_side.cpp`
- **Phase 2:** the same path with `p2` in place of `p1`.

---

## Phase 1: exact edits

**1. Replace** everything from `volatile bool s_pt_ready` down to the closing `}` of `msc_read_cb` ([device_side.cpp:45-83](src/device_side.cpp#L45-L83)) with:

```cpp
volatile bool s_pt_ready = false; // drive identified and presented

// The phone read that is waiting for the drive (only one at a time)
static bool s_waiting = false;
static uint32_t s_wait_bytes = 0;

// Drive side (runs in tuh_task()): the drive has finished the read
static bool pt_read_done_cb(uint8_t dev_addr,
                            const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (!s_waiting) {
    return true; // already failed by passthrough_withdraw()
  }
  s_waiting = false;
  s_last_io_ms = millis();
  bool const ok = (cb_data->csw->status == 0);
  // TinyUSB now sends the data to the phone (or reports the error)
  tud_msc_async_io_done(ok ? (int32_t)s_wait_bytes : -1, false);
  return true;
}

// Phone side (runs in tud_task()): called for each piece of a phone read.
// Starts the drive read and returns without waiting; pt_read_done_cb()
// finishes it.
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  if (!s_pt_ready) {
    return -1;
  }
  uint16_t const blocks = (uint16_t)(bufsize / 512);

  // The drive takes one command at a time. If it's busy (e.g. it was just
  // identified, or a speed test is running), TinyUSB asks again later.
  if (!tuh_msc_read10(s_drive_addr, 0, buffer, lba, blocks, pt_read_done_cb,
                      0)) {
    return TUD_MSC_RET_BUSY;
  }
  s_waiting = true;
  s_wait_bytes = bufsize;
  return TUD_MSC_RET_ASYNC;
}
```

**2. In `passthrough_withdraw()`,** add this right after `usb_msc.setUnitReady(false);`:

```cpp
  // Drive gone mid-read: fail that read, or TinyUSB waits on it forever
  if (s_waiting) {
    s_waiting = false;
    tud_msc_async_io_done(-1, false);
  }
```

---

## Phase 2: exact edits, starting from Phase 1

**1. Add this include** after `#include "host_side.h"`:

```cpp
#include "speed_test.h"
```

**2. Section header comment:** replace these two lines

```cpp
// Every READ(10) from the phone/PC becomes a READ(10) to the flash drive,
// straight into TinyUSB's device buffer (no copy). This is a prototype:
```

with

```cpp
// Every READ(10) from the phone/PC is served from the flash drive, read
// ahead in 16 KB pieces: the drive reads the next piece while the current
// one goes to the phone. This is a prototype:
```

**3. Replace the Phase 1 block** (`volatile bool s_pt_ready` down to the end of `msc_read_cb`) with:

```cpp
volatile bool s_pt_ready = false; // drive identified and presented
static uint32_t s_block_count = 0; // size of the presented drive, in blocks

// Read-ahead buffer: while TinyUSB sends one piece to the phone, the drive
// reads the next piece into here. One piece = 16 KB = 32 blocks.
// Default placement is DTCM (uncached), so the drive can write it directly.
static constexpr uint16_t kAheadBlocks = CFG_TUD_MSC_EP_BUFSIZE / 512;
static uint8_t s_ahead[CFG_TUD_MSC_EP_BUFSIZE] __attribute__((aligned(32)));
enum AheadState : uint8_t {
  kAheadEmpty,   // nothing useful in the buffer
  kAheadFilling, // the drive is reading into it now
  kAheadReady,   // holds s_ahead_blocks blocks, starting at s_ahead_lba
};
static AheadState s_ahead_state = kAheadEmpty;
static uint32_t s_ahead_lba = 0;
static uint16_t s_ahead_blocks = 0;

// The phone read that is waiting for the buffer to fill (only one at a time)
static bool s_waiting = false;
static void *s_wait_buf = nullptr;
static uint32_t s_wait_lba = 0;
static uint16_t s_wait_blocks = 0;

static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data);

// True if the buffer covers all of these blocks
static bool ahead_has(uint32_t lba, uint16_t blocks) {
  return lba >= s_ahead_lba && lba + blocks <= s_ahead_lba + s_ahead_blocks;
}

// Start the drive reading one piece, beginning at lba, into the buffer.
// False if the drive is busy or lba is past the end of the drive.
static bool ahead_start(uint32_t lba) {
  if (lba >= s_block_count) {
    return false;
  }
  uint32_t const left = s_block_count - lba;
  uint16_t const blocks = left < kAheadBlocks ? (uint16_t)left : kAheadBlocks;
  if (!tuh_msc_read10(s_drive_addr, 0, s_ahead, lba, blocks, ahead_done_cb,
                      0)) {
    return false;
  }
  s_ahead_lba = lba;
  s_ahead_blocks = blocks;
  s_ahead_state = kAheadFilling;
  return true;
}

// Copy blocks from the buffer into TinyUSB's buffer (dst) for the phone.
// Once the phone has taken the last blocks in the buffer, start reading the
// next piece.
static void copy_to_phone(void *dst, uint32_t lba, uint16_t blocks) {
  memcpy(dst, s_ahead + (lba - s_ahead_lba) * 512, (uint32_t)blocks * 512);
  s_last_io_ms = millis();

  uint32_t const end = s_ahead_lba + s_ahead_blocks;
  if (lba + blocks == end) {
    s_ahead_state = kAheadEmpty;
    if (!s_bench.active) { // stay out of the speed test's way
      ahead_start(end);
    }
  }
}

// Drive side (runs in tuh_task()): the drive has finished filling the buffer
static bool ahead_done_cb(uint8_t dev_addr,
                          const tuh_msc_complete_data_t *cb_data) {
  (void)dev_addr;
  if (s_ahead_state != kAheadFilling) {
    return true; // drive was withdrawn meanwhile
  }
  bool const ok = (cb_data->csw->status == 0);
  s_ahead_state = ok ? kAheadReady : kAheadEmpty;
  if (!s_waiting) {
    return true; // read ahead; the phone hasn't asked for it yet
  }
  s_waiting = false;
  if (!ok) {
    tud_msc_async_io_done(-1, false); // TinyUSB reports the error
    return true;
  }
  copy_to_phone(s_wait_buf, s_wait_lba, s_wait_blocks);
  // TinyUSB now sends the data to the phone
  tud_msc_async_io_done((int32_t)s_wait_blocks * 512, false);
  return true;
}

// Phone side (runs in tud_task()): called for each piece of a phone read.
// Never waits:
//   already in the buffer  -> copy it and answer now
//   being read into it now -> answer when it arrives (ahead_done_cb())
//   drive busy             -> TinyUSB asks again later
//   otherwise              -> start reading it, answer when it arrives
int32_t msc_read_cb(uint32_t lba, void *buffer, uint32_t bufsize) {
  if (!s_pt_ready) {
    return -1;
  }
  uint16_t const blocks = (uint16_t)(bufsize / 512);
  bool const in_buffer = ahead_has(lba, blocks);

  if (s_ahead_state == kAheadReady && in_buffer) {
    copy_to_phone(buffer, lba, blocks);
    return (int32_t)bufsize;
  }
  if (s_ahead_state == kAheadFilling && !in_buffer) {
    return TUD_MSC_RET_BUSY; // drive is reading a piece the phone didn't want
  }
  if (s_ahead_state != kAheadFilling && !ahead_start(lba)) {
    return TUD_MSC_RET_BUSY; // drive busy (speed test, drive identification)
  }
  s_waiting = true;
  s_wait_buf = buffer;
  s_wait_lba = lba;
  s_wait_blocks = blocks;
  return TUD_MSC_RET_ASYNC;
}
```

**4. In `passthrough_present()`,** add these right before `s_pt_ready = true;`:

```cpp
  s_block_count = block_count;
  s_ahead_state = kAheadEmpty;
```

**5. In `passthrough_withdraw()`,** add one line above the Phase 1 `if (s_waiting)` block:

```cpp
  s_ahead_state = kAheadEmpty;
```

The tests and CHANGELOG entries from my last message still apply. Only the variable names in them changed. `lib/` is still missing from your project folder, so extract `lib.zip` into it before you build.

---
## You

Does anything else in the other source files need to be changed?

---
## Claude

**No. The rest of the code needs no changes.** The scratch builds that passed had every file except `device_side.cpp` untouched. I also searched the other source files and README for anything that depends on the old read code:

- **[device_side.h](src/device_side.h):** `msc_read_cb` keeps the same signature. Every new variable and helper is `static`, so nothing new needs an `extern`. The existing externs (`s_pt_ready`, `s_last_io_ms`) are unchanged and still `volatile`.
- **[main.cpp](src/main.cpp):** it registers `msc_read_cb` and reads `s_pt_ready` and `s_last_io_ms` for the LED and status line. The new code still sets those exactly as before.
- **[host_side.cpp](src/host_side.cpp):** it still calls `passthrough_present()` and `passthrough_withdraw()`. Those two functions handle the new cleanup themselves.
- **[speed_test.cpp](src/speed_test.cpp):** no changes. Phase 2 only reads `s_bench.active`, which is already declared in `speed_test.h`.
- **No leftovers:** nothing outside `device_side.cpp` used `s_rd_done`, `s_rd_ok` or `kPassthroughTimeoutMs`.

**One optional wording fix.** The `b` command description in [config.h](src/config.h) and [README.md:51](README.md#L51) says "Phone/PC reads may fail while it runs." That's still roughly true, but the reason changes. Phone reads now wait for the speed test to finish, and they only fail if the test outlasts the phone's own timeout. A more accurate wording would be "Phone/PC reads wait while it runs, and may time out." It's a comment and doc change only, so it's your call.

The comment in the vendored Teensy port's `yield()` about separate re-entry guards is still accurate. The new code just no longer relies on it, so leave the library alone.

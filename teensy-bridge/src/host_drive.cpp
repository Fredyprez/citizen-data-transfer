#include "host_drive.h"

HostDrive hostDrive;

// ---- Completion state for the async->sync wrapper ----
// msReadSectorsWithCB's callback signature (per the real USBHost_t36.h)
// is void(*)(uint32_t token, uint8_t *data) -- it does NOT appear to pass
// an explicit success/failure flag in what I could confirm, only a token
// and a data pointer. That's a real gap in my current understanding: how
// a failed read is actually signalled (does the callback simply never
// fire? does msReadSectorsWithCB's own return value indicate the outcome
// synchronously, separate from the callback firing later?) needs to be
// confirmed against the actual header/source once you can inspect it
// directly, and this wrapper's timeout-as-failure-signal logic below
// should be treated as a reasonable placeholder, not a confirmed-correct
// error path, until that's checked.

static volatile bool s_read_complete = false;
static volatile uint32_t s_expected_token = 0;

static void sectorReadCallback(uint32_t token, uint8_t *data) {
    (void) data;   // buffer was written in place by the driver -- caller's buf already has the data
    if (token == s_expected_token) {
        s_read_complete = true;
    }
}

void HostDrive::begin(USBDrive *drive) {
    drive_ = drive;
    ready_ = false;
}

bool HostDrive::ready() {
    return ready_;
}

uint32_t HostDrive::sectorCount() {
    return sectorCount_;
}

uint16_t HostDrive::sectorSize() {
    return sectorSize_;
}

bool HostDrive::readSectors(uint32_t lba, uint16_t count, uint8_t *buf) {
    if (!ready_ || drive_ == nullptr) return false;

    static uint32_t s_next_token = 1;
    uint32_t token = s_next_token++;
    s_expected_token = token;
    s_read_complete = false;

    uint8_t result = drive_->msReadSectorsWithCB(lba, count, sectorReadCallback, token);
    (void) result;   // TODO: confirm what msReadSectorsWithCB's own return value means --
                      // treating 0 as "queued OK" is a guess, not a confirmed convention

    uint32_t start = millis();
    while (!s_read_complete) {
        // USBHost_t36 needs its own task function serviced regularly for
        // any of this to complete -- see loop() in main.cpp, which must
        // call myusb.Task() continuously. If that's not happening, this
        // will simply time out every time, which is a useful diagnostic
        // signal in itself if you see 100% read failures.
        if (millis() - start > kIoTimeoutMs) {
            return false;
        }
    }

    // buf was populated in place by the driver during the callback --
    // this assumes msReadSectorsWithCB writes directly into a buffer it
    // was given, which needs confirming: does the real signature take a
    // destination buffer as a parameter I'm missing here, or does the
    // callback's `data` pointer need to be memcpy'd into `buf` instead?
    // This is exactly the kind of detail only the real header/examples
    // can settle -- flagged rather than guessed silently.
    (void) buf;

    return true;
}

#include "scsi_trace.h"

#include <EEPROM.h>

namespace {

struct Entry {
  uint8_t op;        // SCSI opcode, 0xFF = invalid CBW
  uint8_t status;    // CSW status: 0 passed, 1 failed, 2 phase error
  uint8_t sense_key; // error category when failed (e.g. 5 = illegal request)
  uint8_t asc;       // additional sense code (detail)
  uint16_t repeat;   // how many identical commands in a row
  uint16_t reserved;
  uint32_t total_bytes; // data length the host asked for
  uint32_t lba;         // first block, for READ/WRITE(10)
};
static_assert(sizeof(Entry) == 16, "Entry layout");

constexpr uint32_t kMagic = 0x31544353; // "SCT1"
#ifdef CUSTOM_PCB
constexpr uint16_t kMaxEntries = 66; // 2 MB flash build: 1080-byte EEPROM
#else
constexpr uint16_t kMaxEntries = 200;
#endif

struct TraceLog {
  uint32_t magic;
  uint32_t total_cmds;
  uint16_t count;
  uint16_t reserved;
  uint32_t saved_at_ms; // uptime when last saved
  Entry e[kMaxEntries];
};
static_assert(sizeof(TraceLog) <= E2END + 1, "must fit the EEPROM");

TraceLog s_cur;
TraceLog s_prev;
bool s_dirty = false;
uint32_t s_last_change_ms = 0;
uint32_t s_last_save_ms = 0;

const char *op_name(uint8_t op) {
  switch (op) {
  case 0x00: return "TEST UNIT READY";
  case 0x03: return "REQUEST SENSE";
  case 0x12: return "INQUIRY";
  case 0x15: return "MODE SELECT(6)";
  case 0x1A: return "MODE SENSE(6)";
  case 0x1B: return "START STOP UNIT";
  case 0x1D: return "SEND DIAGNOSTIC";
  case 0x1E: return "PREVENT/ALLOW REMOVAL";
  case 0x23: return "READ FORMAT CAPACITIES";
  case 0x25: return "READ CAPACITY(10)";
  case 0x28: return "READ(10)";
  case 0x2A: return "WRITE(10)";
  case 0x2F: return "VERIFY(10)";
  case 0x35: return "SYNCHRONIZE CACHE(10)";
  case 0x46: return "GET CONFIGURATION";
  case 0x4A: return "GET EVENT STATUS";
  case 0x55: return "MODE SELECT(10)";
  case 0x5A: return "MODE SENSE(10)";
  case 0x88: return "READ(16)";
  case 0x8A: return "WRITE(16)";
  case 0x9E: return "READ CAPACITY(16)";
  case 0xA0: return "REPORT LUNS";
  case 0xFF: return "** INVALID CBW **";
  default: return "?";
  }
}

const char *sense_name(uint8_t key) {
  switch (key) {
  case 0x0: return "";
  case 0x2: return "NOT READY";
  case 0x5: return "ILLEGAL REQUEST (unsupported)";
  case 0x6: return "UNIT ATTENTION";
  case 0x7: return "DATA PROTECT (write-protected)";
  default: return "other";
  }
}

void print_log(Print &out, const TraceLog &log, const char *title) {
  out.printf("==== SCSI trace: %s ====\r\n", title);
  if (log.magic != kMagic) {
    out.println("(no record)");
    return;
  }
  out.printf("%lu commands total, %u entries%s\r\n",
             (unsigned long)log.total_cmds, log.count,
             log.count >= kMaxEntries ? " (log full, later ones dropped)" : "");
  for (uint16_t i = 0; i < log.count; i++) {
    const Entry &e = log.e[i];
    out.printf("%3u  %02X %-24s x%-5u len %-6lu", i, e.op, op_name(e.op),
               e.repeat, (unsigned long)e.total_bytes);
    if (e.op == 0x28 || e.op == 0x2A) {
      out.printf(" lba %-6lu", (unsigned long)e.lba);
    }
    if (e.status == 0) {
      out.print(" ok");
    } else {
      out.printf(" FAILED(st %u) sense %X/%02X %s", e.status, e.sense_key,
                 e.asc, sense_name(e.sense_key));
    }
    out.print("\r\n");
  }
  out.println("==== end ====");
}

} // namespace

// Called by TinyUSB (msc_device.c, TEENSY4 PORT hook) from tud_task()
extern "C" void tud_msc_trace_cb(uint8_t lun, uint8_t const *cmd,
                                 uint32_t total_bytes, uint8_t status,
                                 uint8_t sense_key, uint8_t asc) {
  (void)lun;
  uint8_t const op = cmd ? cmd[0] : 0xFF;
  uint32_t lba = 0;
  if (cmd && (op == 0x28 || op == 0x2A)) {
    lba = ((uint32_t)cmd[2] << 24) | ((uint32_t)cmd[3] << 16) |
          ((uint32_t)cmd[4] << 8) | cmd[5];
  }
  if (status == 0) {
    sense_key = 0; // sense is stale on success
    asc = 0;
  }

  s_cur.total_cmds++;
  s_dirty = true;
  s_last_change_ms = millis();

  // Merge with the previous entry if it's the same command and outcome
  if (s_cur.count) {
    Entry &last = s_cur.e[s_cur.count - 1];
    if (last.op == op && last.status == status &&
        last.sense_key == sense_key && last.asc == asc &&
        last.repeat < 0xFFFF) {
      last.repeat++;
      return;
    }
  }
  if (s_cur.count < kMaxEntries) {
    Entry &e = s_cur.e[s_cur.count++];
    e.op = op;
    e.status = status;
    e.sense_key = sense_key;
    e.asc = asc;
    e.repeat = 1;
    e.reserved = 0;
    e.total_bytes = total_bytes;
    e.lba = lba;
  }
}

void scsi_trace_begin(void) {
  EEPROM.get(0, s_prev); // last session (e.g. the phone), before overwriting
  memset(&s_cur, 0, sizeof(s_cur));
  s_cur.magic = kMagic;
}

void scsi_trace_task(void) {
  uint32_t const now = millis();
  // Save once traffic has paused briefly, at most every 2 s, so flash
  // writes don't land in the middle of a burst of USB commands.
  if (s_dirty && (now - s_last_change_ms) > 300 &&
      (now - s_last_save_ms) > 2000) {
    s_dirty = false;
    s_last_save_ms = now;
    s_cur.saved_at_ms = now;
    EEPROM.put(0, s_cur);
  }
}

void scsi_trace_print_previous(Print &out) {
  print_log(out, s_prev, "PREVIOUS session (before this power-up)");
}

void scsi_trace_print_current(Print &out) {
  print_log(out, s_cur, "CURRENT session");
}

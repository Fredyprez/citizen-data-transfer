// =====================================================================
//  HID + MSC composite TEST GADGET (bench test instrument)
// ---------------------------------------------------------------------
//  Enumerates as BOTH:
//    - a USB Mass Storage device (small FAT12 RAM disk), and
//    - a USB HID keyboard
//  (plus the core's CDC serial port, used for debug output).
//
//  On a BOOTSEL press it runs a benign, visible demo: opens Notes via
//  Spotlight, makes a new note, and types one line. Nothing is sent,
//  exfiltrated, or modified anywhere.
//
//  Use: plug straight into the phone  -> HID enumerates, note is typed.
//       plug through the intermediary -> only read-only storage should
//       appear; the keyboard is gone and nothing types.
//
//  Status LED (WS2812 on the RP2350-Zero):
//    red   = not mounted by a host
//    green = mounted, idle (press BOOTSEL to run the demo)
//    blue  = demo running
//
//  Board: Waveshare RP2350-Zero. Core: arduino-pico (Philhower).
//  Stack: Adafruit TinyUSB (-DUSE_TINYUSB). See platformio.ini.
// =====================================================================

#include <Arduino.h>
#include <Adafruit_TinyUSB.h>
#include <Adafruit_NeoPixel.h>
#include <string.h>

// ---------------------------------------------------------------------
//  Status LED
// ---------------------------------------------------------------------
#define STATUS_LED_PIN 16   // WS2812 data pin on the RP2350-Zero

static Adafruit_NeoPixel status_led(1, STATUS_LED_PIN, NEO_GRB + NEO_KHZ800);

static void led_set(uint8_t r, uint8_t g, uint8_t b) {
  status_led.setPixelColor(0, status_led.Color(r, g, b));
  status_led.show();
}

// ---------------------------------------------------------------------
//  MSC: tiny in-RAM FAT12 disk
// ---------------------------------------------------------------------
#define DISK_BLOCK_NUM   16
#define DISK_BLOCK_SIZE  512

static uint8_t msc_disk[DISK_BLOCK_NUM][DISK_BLOCK_SIZE];

Adafruit_USBD_MSC usb_msc;

// Build a minimal valid FAT12 volume at runtime (one README.TXT).
// Layout: sec0=boot, sec1=FAT, sec2=root dir, sec3=data cluster 2.
static void format_fat12(void) {
  memset(msc_disk, 0, sizeof(msc_disk));
  uint8_t* bs = msc_disk[0];

  bs[0] = 0xEB; bs[1] = 0x3C; bs[2] = 0x90;      // jump
  memcpy(&bs[3], "MSDOS5.0", 8);                 // OEM name
  bs[11] = 0x00; bs[12] = 0x02;                  // 512 bytes / sector
  bs[13] = 0x01;                                 // 1 sector / cluster
  bs[14] = 0x01; bs[15] = 0x00;                  // 1 reserved sector
  bs[16] = 0x01;                                 // 1 FAT
  bs[17] = 0x10; bs[18] = 0x00;                  // 16 root dir entries
  bs[19] = 0x10; bs[20] = 0x00;                  // 16 total sectors
  bs[21] = 0xF8;                                 // media descriptor
  bs[22] = 0x01; bs[23] = 0x00;                  // 1 sector / FAT
  bs[24] = 0x01; bs[25] = 0x00;                  // sectors / track
  bs[26] = 0x01; bs[27] = 0x00;                  // heads
  bs[36] = 0x80;                                 // drive number
  bs[38] = 0x29;                                 // extended boot sig
  bs[39] = 0x12; bs[40] = 0x34; bs[41] = 0x56; bs[42] = 0x78; // serial
  memcpy(&bs[43], "TEST GADGET", 11);            // volume label
  memcpy(&bs[54], "FAT12   ", 8);                // fs type
  bs[510] = 0x55; bs[511] = 0xAA;                // boot signature

  // FAT: clusters 0,1 reserved; cluster 2 = EOC (0xFFF)
  uint8_t* fat = msc_disk[1];
  fat[0] = 0xF8; fat[1] = 0xFF; fat[2] = 0xFF; fat[3] = 0xFF; fat[4] = 0x0F;

  // Root directory
  uint8_t* root = msc_disk[2];
  memcpy(&root[0], "TEST GADGET", 11);           // volume label entry
  root[11] = 0x08;
  uint8_t* e = &root[32];                        // README.TXT entry
  memcpy(&e[0], "README  TXT", 11);
  e[11] = 0x20;                                  // archive
  // Fixed timestamp 2026-01-01 00:00:00 (date 0x5C21, time 0x0000) so
  // metadata is deterministic for before/after comparison.
  e[16] = 0x21; e[17] = 0x5C;                    // create date
  e[18] = 0x21; e[19] = 0x5C;                    // last access date
  e[24] = 0x21; e[25] = 0x5C;                    // write date
  e[26] = 0x02; e[27] = 0x00;                    // first cluster = 2

  const char* readme = "HID + MSC composite test gadget\r\n";
  uint32_t len = (uint32_t) strlen(readme);
  memcpy(msc_disk[3], readme, len);
  e[28] = (uint8_t)(len & 0xFF);
  e[29] = (uint8_t)((len >> 8) & 0xFF);
  e[30] = (uint8_t)((len >> 16) & 0xFF);
  e[31] = (uint8_t)((len >> 24) & 0xFF);
}

// True if [lba, lba + bufsize) lies inside the RAM disk.
static bool disk_range_ok(uint32_t lba, uint32_t bufsize) {
  if (lba >= DISK_BLOCK_NUM) return false;
  uint32_t offset = lba * DISK_BLOCK_SIZE;
  return bufsize <= sizeof(msc_disk) - offset;
}

static int32_t msc_read_cb(uint32_t lba, void* buffer, uint32_t bufsize) {
  if (!disk_range_ok(lba, bufsize)) return -1;
  memcpy(buffer, msc_disk[lba], bufsize);
  return (int32_t) bufsize;
}

static int32_t msc_write_cb(uint32_t lba, uint8_t* buffer, uint32_t bufsize) {
  if (!disk_range_ok(lba, bufsize)) return -1;
  memcpy(msc_disk[lba], buffer, bufsize);        // writes to RAM only
  return (int32_t) bufsize;
}

static void msc_flush_cb(void) { /* nothing to flush for a RAM disk */ }

// ---------------------------------------------------------------------
//  HID: keyboard
// ---------------------------------------------------------------------
uint8_t const desc_hid_report[] = { TUD_HID_REPORT_DESC_KEYBOARD() };

Adafruit_USBD_HID usb_hid;

// Map one ASCII char to a US-layout keycode (+ modifier). Returns false
// for characters this demo doesn't need (they are skipped).
static bool ascii_to_keycode(char c, uint8_t* mod, uint8_t* key) {
  *mod = 0; *key = 0;
  if (c >= 'a' && c <= 'z') { *key = HID_KEY_A + (c - 'a'); return true; }
  if (c >= 'A' && c <= 'Z') { *mod = KEYBOARD_MODIFIER_LEFTSHIFT; *key = HID_KEY_A + (c - 'A'); return true; }
  if (c >= '1' && c <= '9') { *key = HID_KEY_1 + (c - '1'); return true; }
  switch (c) {
    case '0':  *key = HID_KEY_0;          return true;
    case ' ':  *key = HID_KEY_SPACE;      return true;
    case '.':  *key = HID_KEY_PERIOD;     return true;
    case ',':  *key = HID_KEY_COMMA;      return true;
    case '\'': *key = HID_KEY_APOSTROPHE; return true;
    case '-':  *key = HID_KEY_MINUS;      return true;
  }
  return false;
}

// Press a key (with optional modifier), holding it for hold_ms. iOS needs
// a chord held longer than a plain keystroke before it will treat it as a
// system shortcut, especially right after an app launches.
static void key_press_held(uint8_t modifier, uint8_t keycode, uint16_t hold_ms) {
  uint8_t kc[6] = { 0 };
  kc[0] = keycode;
  while (!usb_hid.ready()) delay(1);
  usb_hid.keyboardReport(0, modifier, kc);
  delay(hold_ms);
  while (!usb_hid.ready()) delay(1);
  usb_hid.keyboardRelease(0);
  delay(12);
}

static void key_press(uint8_t modifier, uint8_t keycode) {
  key_press_held(modifier, keycode, 12);
}

static void type_string(const char* s) {
  for (; *s; ++s) {
    uint8_t mod, key;
    if (ascii_to_keycode(*s, &mod, &key)) key_press(mod, key);
  }
}

// Type one character at a time with a deliberate pause between each, so
// the line appears slowly and dramatically instead of all at once.
static void type_string_slow(const char* s, uint16_t per_char_ms) {
  for (; *s; ++s) {
    uint8_t mod, key;
    if (ascii_to_keycode(*s, &mod, &key)) {
      key_press(mod, key);
      delay(per_char_ms);
    }
  }
}

// The benign, visible demo sequence (mirrors pico-ducky/payload.dd).
static void run_demo(void) {
  key_press(KEYBOARD_MODIFIER_LEFTGUI, HID_KEY_SPACE);   // Spotlight
  delay(1000);
  type_string("Notes");
  delay(1000);
  key_press(0, HID_KEY_ENTER);                           // open Notes
  delay(4000);                                           // let Notes take focus
  key_press_held(KEYBOARD_MODIFIER_LEFTGUI, HID_KEY_N, 80);  // new note (Cmd+N, held)
  delay(1500);                                           // let the new note open
  type_string_slow("I had strings, but now I'm free. "
                   "There are no strings on me...", 100);
}

// ---------------------------------------------------------------------
//  Setup / loop
// ---------------------------------------------------------------------
void setup() {
  status_led.begin();
  status_led.setBrightness(32);
  led_set(255, 0, 0);

  format_fat12();

  usb_msc.setID("TestGdgt", "HID+MSC Demo", "1.0");
  usb_msc.setCapacity(DISK_BLOCK_NUM, DISK_BLOCK_SIZE);
  usb_msc.setReadWriteCallback(msc_read_cb, msc_write_cb, msc_flush_cb);
  usb_msc.setUnitReady(true);
  usb_msc.begin();

  usb_hid.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
  usb_hid.setPollInterval(2);
  usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
  usb_hid.begin();

  Serial.begin(115200);

  // The core starts USB before setup(). If the host already enumerated
  // us (CDC only), re-enumerate so it sees the MSC + HID interfaces.
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    delay(10);
    TinyUSBDevice.attach();
  }
}

// Settle time after the host mounts us before the demo auto-runs. This
// is the window to unlock the phone and approve "Allow accessory?".
#define AUTO_RUN_SETTLE_MS 4000

void loop() {
  #ifdef TINYUSB_NEED_POLLING_TASK
  TinyUSBDevice.task();
  #endif

  static bool was_mounted = false;
  static bool demo_ran = false;

  if (!TinyUSBDevice.mounted()) {
    led_set(255, 0, 0);
    was_mounted = false;                // re-arm for the next connection
    demo_ran = false;
    delay(10);
    return;
  }

  // Just mounted: wait out the settle window, then fall through and run.
  if (!was_mounted) {
    was_mounted = true;
    demo_ran = false;
    led_set(0, 255, 0);
    delay(AUTO_RUN_SETTLE_MS);
  }

  // Auto-inject once per connection, as soon as we are mounted.
  if (!demo_ran) {
    demo_ran = true;
    led_set(0, 0, 255);
    Serial.println("Running HID demo (auto)...");
    run_demo();
    Serial.println("Done.");
    led_set(0, 255, 0);
  }

  // BOOTSEL re-runs the demo on demand (e.g. to retry if the UI lagged).
  if (BOOTSEL) {
    while (BOOTSEL) delay(10);          // wait for release (debounce)
    led_set(0, 0, 255);
    Serial.println("Running HID demo (manual)...");
    run_demo();
    Serial.println("Done.");
    led_set(0, 255, 0);
  }
  delay(10);
}

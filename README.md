This is the full integrated project — host-side drive reading (USBHost_t36) and device-side MSC presentation (Adafruit TinyUSB), wired together through HostDrive, with read-only enforcement built into msc_write_cb from the start.

Two real gaps to close before this fully works, both clearly marked in the code with TODO comments:

Drive capacity/sector count — main.cpp currently has no confirmed way to query this from USBDrive, so the phone will see a zero-capacity volume until you find the real method name. Once you build this and PlatformIO downloads USBHost_t36.h locally, grep it for Sector/Capacity/Size near the USBDrive class and utility/msc.h — that'll resolve it fast, much faster than more searching on my end.
Geometry validation — I stubbed hostDrive.readySet(true) unconditionally rather than adding back the RP2350 version's block-size/count sanity checks, since there's nothing real to validate yet given gap #1. Worth restoring that check once real geometry is flowing.

The one thing I genuinely can't tell you will work: whether USBHost_t36 and Adafruit TinyUSB coexist peacefully running at the same time. I've flagged this prominently in platformio.ini itself, not just buried in a code comment, because it's the single biggest open risk in this whole approach — if the two stacks conflict over interrupts or DMA, that's a real architecture problem, not a quick fix.

Suggested order of operations once you build: first confirm it compiles at all (that alone validates a lot of my API guesses), then resolve the capacity TODO, then the real test — plug in a drive and see whether the phone sees anything, even before worrying about whether the actual bytes are correct. That first "does a volume even appear" moment is where we'll learn whether the dual-stack coexistence concern is real.
-Claude

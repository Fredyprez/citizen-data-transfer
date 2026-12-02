# Team 4 MVP1 review checklist, with status

From the professor's Week 12 MVP1 review (Scot Hollingsworth, with notes
from Brad Lawrence, November 16, 2026). Status as of 2026-11-29, checked
against the repository. Nothing has been tested on the custom PCB yet.

**Key:**
- [x] Done
- [~] Partly done: the note says what's missing
- [ ] Open

The slides, the SRS/DDD, sponsor questions and the timesheet aren't in the
repo, so none of those could be confirmed. They're marked open.

## The 12 actions before the final demo
- [~] **Dated PCB plan with a fallback.** The PCB has booted firmware (2026-11-19), and test procedures P1–P13 are written in `Diagnostic Build 1.3d/docs/TESTING.md`. Only P1 has passed (image hash). There's still no dated plan and no fallback.
- [~] **Run and present the S1.1 rejection set.** Run: every device in the set was rejected. GPT, NTFS, corrupted boot sector, keyboard and network adapter on 2026-11-29; the Pico HID+storage gadget on 2026-11-15 (see "Rejection set results" below). Still to do: present it on slide 10.
- [x] **Fix the fail-open path for blocks over 512 bytes.** Fixed in 1.3 (2026-11-25): rejected before anything is read. *Not yet run on hardware.*
- [ ] Security slide: threat model, and why the bridge is safer than a direct connection
- [ ] Confirm Axon scanning with the sponsor; state it in the presentation
- [x] **Decide on the acquisition record (S4.1 criterion 5) with the sponsor.** Decided 2026-12-01: the sponsor says the hash tests and Axon's logging system fulfil it. Nothing to build.
- [x] **Test exFAT, a second phone, Android, and a USB-C drive through an adapter.**
  - Android and a second phone: Galaxy A16 5G, Fredy Perez (see "Android test results" below)
  - exFAT and the USB-C drive through an adapter: one test, since the exFAT drive is a USB-C drive. Samuel Luongo, 2026-11-27 (see "exFAT / USB-C drive test results" below).
- [~] **Secure boot and removal of the serial console.** The serial console is removed from both field builds, which also removes the 134-baud bootloader path. HAB is not set up; it's listed as a known limitation in the PCB README.
- [ ] One requirements summary slide with a legend and totals, matching the test slides
- [ ] State that prompt injection doesn't apply (no AI)
- [ ] Move the agenda slide, remove template text and placeholders, fix slide 16
- [ ] Update the DDD/SRS footers; add a risk register and traceability to the DDD

## Requirements slides
- [ ] Make status agree with the test slides. S3.1, S3.3 and S4.1 should not be green.
- [ ] Add a legend for the status dots
- [ ] Show totals: the original count and how many are done
- [ ] Use one summary slide instead of four
- [ ] Expand the requirement wording
- [ ] Fix the requirements table formatting (Brad)
- [~] Answer the logging question: S4.1 criterion 5. The sponsor's answer (2026-12-01): the hash tests and Axon's logging system fulfil it. Still to do: put it on the slides.

## Test plan
- [~] Add S1.1 test case 5 (the rejection set) to slide 10, with results. All tests run and passed; the slide still needs updating.
- [x] Second phone (S1.4 test case 6): Galaxy A16 5G
- [x] USB-C drive through an adapter (S3.3 test case 7): the exFAT USB-C drive, 2026-11-27
- [x] Test Android, or drop the claim: tested on the Galaxy A16 5G. Everything passed except speed.
- [~] **Android 1 GB speed: 18.87 MB/s, below 20 MB/s.** Explained: it was measured on the upload to Axon in the browser, and the upload is the bottleneck, not the bridge. For the S2.2 record, still time a local copy from the bridge to the phone's own storage. That measures the bridge itself, as the iPhone's 31.3 MB/s did.
- [x] exFAT in S1.3, S1.4 and S4.1: Samuel Luongo, 2026-11-27, iPhone 17e (details below)
- [ ] Put a date on the PCB timeline on slide 16, covering S2.2, S3.1 and S3.2, with a fallback

## Security
- [ ] Slide on the protocol-level air gap: mass storage only, power cut on rejection, no writes to the drive, two-layer write refusal
- [~] Network adapter answer, backed by the rejection set test. Tested 2026-11-29: a USB-to-Ethernet adapter was rejected. Still to do: put it in the presentation.
- [ ] Say that the bridge isn't a content scanner and that Axon and policy handle malware (after confirming with the sponsor)
- [ ] Mention ISO/IEC 27037 and Fla. Stat. 90.901 in the deck
- [x] **Reject drives with blocks over 512 bytes.** Done in 1.3; not run on hardware.
- [~] **Production board: remove bootloader entry, remove the serial console, enable HAB.**
  - Serial console and the 134-baud path: removed in the field builds.
  - Program button: doesn't apply to the PCB, which uses a boot switch instead.
  - HAB: not done. Anyone with the board, the boot switch and NXP's tools can reflash it.
- [ ] **Fuzz-test the partition and boot-sector checks.** There are 12 unit tests for `fs_parse`, but no malformed-image fuzzing.
- [x] **Read timeout for a stuck drive.** Added in 1.3: a drive is rejected after 20 s of not answering during a read or during the checks. Not run on hardware: P11's method isn't decided, and the iPhone's own timeout isn't measured.
- [ ] State that prompt injection doesn't apply

## Demo
- [ ] Narrate the blocking demo: what the attack device tries, what the LED shows, why the phone never sees it
- [~] Show the network adapter and NTFS rejections. Both tested 2026-11-29; still to record them for the demo.

## Presentation cleanup
- [ ] Agenda slide to slide 2; remove the template text and peer review note
- [ ] Remove the stray text box on slide 16
- [ ] Replace the placeholder `email@cse.usf.edu`
- [ ] Rewrite S2.1 (slide 14) as a test result, including the per-part origin record

## Documentation
- [ ] DDD: risk register
- [ ] DDD: behavioral (sequence) view
- [ ] DDD: requirements traceability
- [ ] DDD: footers (October 18, 2026 → v2.0, November 15)
- [ ] DDD: update the threat table to show the block-size and timeout fixes, and the serial console removal
- [ ] SRS: footer ("Date 1, 2026")
- [ ] SRS: reviewer table (Fredy Perez under v1.0)
- [~] DDD: remove the Android claim or back it with a test. The Galaxy A16 5G test backs the claim; the DDD still needs to cite it, along with the speed result.

## Timesheet
- [ ] Confirm Kevin's hours are categorized correctly
- [ ] Recategorize test work logged under code or productive expense

**Summary: 9 done, 10 partly done, the rest open.** The three firmware fixes
still need a run on hardware before the final demo.

## Android test results (Fredy Perez)
Phone: Samsung Galaxy A16 5G. Drive: PNY FAT32 "ESD-USB". Executor / reviewer:
Fredy Perez / Isaac Dube (reviewer recorded 2026-11-30).

| Check | Result |
|---|---|
| OTG setting needed | No, it worked without turning OTG on |
| Time for the drive to appear in Files | 4 s |
| 1 GB transfer speed | **18.87 MB/s**, measured on the upload to Axon in the browser. The upload is the bottleneck, not the bridge (requirement: 20 MB/s). |
| SHA-256, drive → phone and drive → Axon | Matched |
| Writes | None allowed |
| File modifications | None allowed |
| LED | Showed rejected, transferring and ready states |
| Drive removed during use | Phone showed an error |

Details to record before this goes in the test record (SRS format: executor,
reviewer, status):
- [ ] Date of the test
- [ ] Board (Teensy 4.1 or custom PCB) and firmware (Field Release 1.3? Diagnostic Build?)
- [ ] Android version
- [x] Drive and file system: PNY drive, FAT32
- [ ] Dataset: the 10-file set? How many files matched?
- [ ] How the speed was timed, and where the file was copied to (internal storage?)
- [ ] Which device was used for the rejection, and what it was
- [ ] What the write and modify attempts were (delete, rename, new file, edit?)
- [ ] Phone cable or adapter (the Teensy has micro-USB)

Next session with the Galaxy A16 5G:
- [ ] Time a 1 GB copy from the bridge to the phone's own storage, not to Axon, 3 times, and take the median. Delete the copy between runs, and replug the bridge so the phone doesn't read from its cache.
- [ ] *(Optional)* Repeat the rejections on Android: GPT, NTFS, keyboard, network adapter. They passed on the iPhone on 2026-11-29.

## exFAT / USB-C drive test results (Samuel Luongo)
One test covers both: the exFAT drive is a USB-C drive, connected through a
USB-C to USB-A adapter.

| | |
|---|---|
| Date | 2026-11-27; dataset hashes and the timed 1 GB copy on 2026-11-29 |
| Board and firmware | Teensy 4.1, Field Release 1.3 (Teensy 4.1) |
| Phone | iPhone 17e |
| Executor / reviewer | Samuel Luongo / Fredy Perez (reviewer recorded 2026-11-30) |
| Drive | USB-C flash drive, exFAT, through a USB-C to USB-A adapter |
| SHA-256 of transferred files | 10 of 10 files in the dataset matched |
| Write refusal (S4.1) | Every write attempt was blocked: the Files app showed the drive as read-only. This is the first protection layer, the SCSI write-protect bit. The second layer, refusing a WRITE(10) that arrives anyway, wasn't reached; the 2026-11-12 Windows test (9 attempts refused) covers it. |
| Speed | 1.01 GB in 31.02 s = **32.6 MB/s** (requirement: 20 MB/s). Close to the iPhone's 31.3 MB/s with the FAT32 USB-A drive on 2026-11-12. |

## Rejection set results (S1.1 test case 5)
Teensy 4.1, Field Release 1.3 (Teensy 4.1), iPhone 17e. Run by Samuel Luongo;
reviewed by Fredy Perez (recorded 2026-11-30), including the 2026-11-15 HID
gadget rejection.
Expected for each: LED double-blinks, nothing appears in Files.

| Date | Device | Setup | Result |
|---|---|---|---|
| 2026-11-15 | Pico HID+MSC gadget | Keyboard plus storage | Rejected (details not recorded) |
| 2026-11-30 | Pico HID+MSC gadget, re-run | Keyboard plus storage. Run by Samuel Luongo; reviewed by Fredy Perez | **Rejected** |
| 2026-11-29 | GPT drive | 29.3 GB USB drive, GPT, one exFAT partition "GPTTEST" (checked with `Get-Disk`) | **Rejected** |
| 2026-11-29 | NTFS drive | Same drive, MBR, one NTFS partition (type `0x07`) "NTFTEST" (checked with `Get-Disk`) | **Rejected** |
| 2026-11-29 | Keyboard | USB keyboard | **Rejected** |
| 2026-11-29 | USB network adapter | USB-to-Ethernet adapter | **Rejected** |
| 2026-11-29 | Corrupted boot sector | Same drive, MBR, one partition at sector 16384 (8 MiB), never formatted, so its boot sector is leftover data, not a FAT/exFAT boot sector. The boot sector's contents weren't read back before the test. | **Rejected** |

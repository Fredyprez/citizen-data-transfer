# PlatformIO post-build step: writes two files for NXP's Secure Provisioning
# Tool (SPT) next to firmware.hex:
#   firmware_spt.hex  the application only, from 0x60002000, for SPT's
#   firmware_spt.bin  build flow: SPT writes its own FCB (0x60000000) and
#                     IVT (0x60001000). The .bin is the same data without
#                     addresses: load it at 0x60002000.
#   firmware_ivt.bin  from 0x60001000: the Teensy core's IVT and boot data,
#                     then the application at 0x60002000. The same layout as
#                     an MCUXpresso SDK image with an XIP boot header; SPT
#                     supplies the FCB. Load it at 0x60001000.
import os
import struct

Import("env")


def make_spt_bins(source, target, env):
    build = env.subst("$BUILD_DIR")
    full = os.path.join(build, "firmware_full.bin")
    env.Execute('"$OBJCOPY" -I ihex -O binary "%s" "%s"'
                % (os.path.join(build, "firmware.hex"), full))
    with open(full, "rb") as f:
        data = bytearray(f.read())  # the hex starts at 0x60000000
    os.remove(full)

    spt_bin = os.path.join(build, "firmware_spt.bin")
    with open(spt_bin, "wb") as f:
        f.write(data[0x2000:])
    # The same as a hex, with its addresses: starts at 0x60002000, start
    # address = the reset handler from the vector table
    # (--change-addresses also shifts the start address, so set it relative)
    reset = struct.unpack_from("<I", data, 0x2004)[0]
    env.Execute('"$OBJCOPY" -I binary -O ihex --change-addresses 0x60002000 '
                '--set-start 0x%08X "%s" "%s"'
                % (reset - 0x60002000, spt_bin,
                   os.path.join(build, "firmware_spt.hex")))

    ivt = data[0x1000:]
    # The Teensy IVT points at a CSF (signature) placeholder used by locked
    # Teensys. This image is unsigned: clear it, like an SDK image.
    struct.pack_into("<I", ivt, 0x18, 0)
    with open(os.path.join(build, "firmware_ivt.bin"), "wb") as f:
        f.write(ivt)
    print("Wrote firmware_spt.bin (load at 0x60002000) and "
          "firmware_ivt.bin (load at 0x60001000)")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.hex", make_spt_bins)

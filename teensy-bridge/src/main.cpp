#include <Arduino.h>
#include <USBHost_t36.h>
#include "host_drive.h"
#include "msc_device.h"

USBHost myusb;
USBDrive myDrive(myusb);

static bool s_was_connected = false;

void setup() {
    Serial.begin(115200);
    while (!Serial) { }
    Serial.println("[bridge] starting");

    myusb.begin();
    mscDeviceBegin();
}

void loop() {
    myusb.Task();
    mscDeviceTask();

    bool connected = (bool) myDrive;

    if (connected && !s_was_connected) {
        Serial.println("[bridge] drive connected");
        hostDrive.begin(&myDrive);

        // TODO -- UNCONFIRMED: could not find USBDrive's capacity/sector
        // count query method via web search (tried twice). Once you have
        // USBHost_t36.h locally (PlatformIO will have downloaded it to
        // its package cache after your first build attempt), grep it for
        // "Sector", "Capacity", "Size" near the USBDrive class definition
        // and utility/msc.h, and set the real values here -- e.g.
        // something like:
        //   hostDrive.setGeometry(myDrive.someCapacityMethod(), 512);
        // (setGeometry doesn't exist yet in host_drive.h -- add a simple
        // setter once you know the real source method to call.)
        // Until this is fixed, sectorCount() returns 0 and the phone will
        // see a zero-capacity volume -- reads won't actually work end to
        // end yet, even though the rest of the pipeline is wired up.

        hostDrive.readySet(true);   // see note in host_drive.h -- ready() flips true
                                     // here since geometry validation isn't wired yet either
        mscDeviceNotifyDriveReady();
    } else if (!connected && s_was_connected) {
        Serial.println("[bridge] drive removed");
        mscDeviceNotifyDriveRemoved();
    }

    s_was_connected = connected;
}


# Firmware

`cLOVER_v*.bin` is the current build, ready to flash. `cLOVER/` is the Arduino sketch it was built from.

To put the `.bin` on a machine that is already running, open the machine's page, tap the account icon, and use Check for updates or Update from a file. For a first flash over USB, building from source, the pages and commands the board answers to, and how homing works, see [docs/FIRMWARE.md](../docs/FIRMWARE.md).

The machine homes every time it starts, including after an update. Clear it before you flash.

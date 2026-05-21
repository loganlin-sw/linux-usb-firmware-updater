# Linux USB Firmware Updater Demo

Small C demo project that shows how a Linux host-side firmware updater can send a firmware image to a USB device with `libusb-1.0`, bulk transfers, and simple SCSI-style command descriptor blocks (CDBs).

This is a demo protocol, not a production updater. Real devices usually require vendor-specific state machines, authentication, version checks, resets, and recovery paths.

## Architecture

- `src/main.c` parses command-line arguments (`VID`, `PID`, firmware path, and `--simulate`) and starts the update.
- `src/usb_device.c` owns `libusb` lifecycle, opens the device by VID/PID, discovers bulk IN/OUT endpoints, claims the interface, and performs bulk transfers.
- `src/scsi_cmd.c` builds basic SCSI CDBs:
  - `INQUIRY` (`0x12`) to identify the target.
  - `WRITE BUFFER` (`0x3B`) to send firmware chunks.
- `src/fw_updater.c` reads the firmware file, sends an `INQUIRY`, streams firmware chunks over bulk OUT, and prints progress percentages.
- `firmware/dummy_fw.bin` is a fake 64 KiB firmware payload for local testing.
- `tests/test_scsi_cmd.c` validates CDB byte layout without requiring USB hardware.

## Prerequisites

On Debian/Ubuntu:

```sh
sudo apt update
sudo apt install build-essential cmake pkg-config libusb-1.0-0-dev
```

On Fedora:

```sh
sudo dnf install gcc cmake pkgconf-pkg-config libusb1-devel
```

## Build

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The updater binary is created at:

```sh
build/usb_fw_updater
```

## Run With The Built-In Simulated Device

The fastest demo path is the built-in simulation mode. It still exercises the updater flow, SCSI CDB creation, firmware chunking, progress reporting, and error handling, but it does not require real USB hardware.

```sh
./build/usb_fw_updater --vid 0x1234 --pid 0xabcd --firmware firmware/dummy_fw.bin --simulate
```

Expected output includes a virtual INQUIRY response and progress from `0%` to `100%`.

Equivalent positional syntax:

```sh
./build/usb_fw_updater 0x1234 0xabcd firmware/dummy_fw.bin --simulate
```

## Run With A Real USB Device

Connect a device that exposes a bulk IN endpoint and a bulk OUT endpoint on one interface, then run:

```sh
sudo ./build/usb_fw_updater --vid 0x1234 --pid 0xabcd --firmware firmware/dummy_fw.bin
```

Replace `0x1234` and `0xabcd` with the device VID/PID. `sudo` may be needed unless a `udev` rule grants access to the device node.

Example `udev` rule:

```text
SUBSYSTEM=="usb", ATTR{idVendor}=="1234", ATTR{idProduct}=="abcd", MODE="0666"
```

Reload rules after adding one:

```sh
sudo udevadm control --reload-rules
sudo udevadm trigger
```

## Simulated USB Device Options

For a full Linux USB simulation, you can also build a small USB gadget or use kernel USB/IP/dummy host-controller tooling, then point this tool at that simulated device's VID/PID. The protocol expected by this demo is intentionally simple:

1. Host sends a 6-byte SCSI `INQUIRY` CDB over bulk OUT.
2. Device returns a 36-byte INQUIRY response over bulk IN.
3. Host repeatedly sends a 10-byte SCSI `WRITE BUFFER` CDB over bulk OUT.
4. Host sends the firmware chunk bytes over bulk OUT.

The included `--simulate` mode is the recommended way to demonstrate the host updater without implementing the device side.

## Error Handling

The tool reports common failures with clear messages:

- Invalid or missing VID/PID arguments.
- Firmware file open/read errors.
- Missing USB device or missing bulk endpoints.
- Interface claim failures.
- Bulk transfer failures and short writes.

## Notes

- The demo limits firmware size to the 24-bit transfer fields used by this simplified `WRITE BUFFER` command.
- Chunks default to 4096 bytes.
- Production firmware update flows should verify image integrity before transfer and confirm device-side status after every stage.

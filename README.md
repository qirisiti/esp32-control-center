# ESP32 Control Center

[![Compile ESP32 sketches](https://github.com/qirisiti/esp32-control-center/actions/workflows/compile.yml/badge.svg)](https://github.com/qirisiti/esp32-control-center/actions/workflows/compile.yml)

Control an ESP32-S3's RGB LED, watch Wi-Fi signal and memory use, and open a
timed window for wireless firmware updates. The board serves the dashboard
directly to a browser on your local network.

Start with [ControlCenterV2](ControlCenterV2/). It plots signal strength and
free RAM every second, shows uptime, CPU frequency and free PSRAM, and
supports rainbow, solid, breathing, pulse and off modes.

## Build and upload

The reference board uses **16 MiB flash**, **8 MiB OPI PSRAM** and an
addressable RGB LED on **GPIO 48**. Check your board's pinout and memory
before using these settings. The build uses Arduino CLI 1.6.1 and Arduino-ESP32 4.0.0.

### 1. Install the board package

With Arduino CLI installed, run these commands from the repository root.

```sh
index=https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index --additional-urls "$index"
arduino-cli core install esp32:esp32@4.0.0 --additional-urls "$index"
cp -n ControlCenterV2/Secrets.h.example ControlCenterV2/Secrets.h
```

### 2. Configure access

Edit `ControlCenterV2/Secrets.h`. Set `ssid` and `password` to your Wi-Fi
credentials. Choose a distinct password of at least 16 characters for each
of the following.

| Setting | Used for | Username |
| --- | --- | --- |
| `dashboardPassword` | Dashboard at `/` | `admin` |
| `otaAdminPassword` | Update controls at `/ota-admin/` | `ota-admin` |
| `otaPassword` | ArduinoOTA firmware uploads | No username |

Keep `Secrets.h` and compiled firmware private. The binaries contain your
credentials. Use a trusted network and keep the HTTP dashboard off the public internet.

### 3. Compile and connect over USB

```sh
board=esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi
arduino-cli compile --fqbn "$board" ControlCenterV2
arduino-cli board list
```

For a first installation, confirm the serial port and replace the example
below. Uploading replaces the firmware on that board.

```sh
port=/dev/ttyUSB0
arduino-cli upload --fqbn "$board" --port "$port" ControlCenterV2
arduino-cli monitor --port "$port" --config baudrate=115200
```

Read the IP address from UART0 and open `http://<device-ip>/` from the same
network. Select **Solid color**, choose a color and apply it to check the LED.

## Lighting and saved settings

Select **Solid color**, set a distinctive color and brightness, then click
**Apply lighting**. Restart the board without erasing flash and reload the
dashboard. The LED and controls should match your selection. OTA should be
locked. ControlCenterV2 saves changed lighting settings together in
non-volatile storage (NVS), a small area of flash.
Reapplying unchanged settings skips the write. Without a valid saved record,
the board starts in rainbow mode at 25% brightness with purple selected.

## Live telemetry

Allow TCP ports 80 and 81 on the trusted LAN. After dashboard authentication,
the browser obtains a token from `/api/stream-token` and sends it as the first
text frame to `ws://<device-ip>:81/ws`. Keep the token private. Up to four
clients can receive the same JSON as `GET /api/status` once per second.
The stream reconnects automatically. Open two tabs and apply a lighting
change in one to check that the other follows unless it has unsaved edits.
Lighting writes still use `POST /api/light`.

### Device information

Expand **Device information** below the usage meters to see the chip model,
revision, core count, Wi-Fi MAC, flash clock, active OTA partition,
Arduino-ESP32 version and firmware compilation date and time. The build
time comes from the compiler, so it may differ from local time.

Opening the panel requests `GET /api/device` with dashboard credentials.
The regular telemetry stream omits the MAC address. Collapse the panel
before sharing screenshots. After an OTA update, reopen it to check the
running slot and build timestamp.

### Storage and memory usage

**PSRAM** stands for **Pseudo-Static Random Access Memory**. It gives the
ESP32-S3 extra working space for larger allocations such as image buffers
and sensor history. Both internal RAM and PSRAM lose their contents when
power is removed. Flash retains firmware and saved settings.

The overview shows **free** PSRAM and the performance graph shows **free**
internal heap. The three bars under **Storage & memory usage** show **used**
space. Each percentage has its own denominator.

| Meter | What counts as used | Capacity |
| --- | --- | --- |
| Firmware slot | Size of the running firmware image | Active application partition |
| Internal heap | Allocated internal memory | Internal heap available to the allocator |
| PSRAM | Allocated external memory | PSRAM available to the allocator |

For example, a 1.08 MiB image fills about **36%** of a 3 MiB slot. The
reference [partition scheme](#3-compile-and-connect-over-usb) divides
16 MiB of flash into two 3 MiB application slots plus data partitions and
system space. OTA writes to the inactive slot. The firmware bar cannot
tell you how much filesystem space is free.

For API clients, the status fields below are in bytes. Multiply each
ratio by 100 to match the dashboard percentage.

| Meter | Ratio from `GET /api/status` or WebSocket telemetry |
| --- | --- |
| Firmware slot | `appBytes / appCapacity` |
| Internal heap | `(heap - ram) / heap` |
| PSRAM | `(psramTotal - psram) / psramTotal` |

**Unavailable** means the reading is missing or invalid. If PSRAM stays
unavailable, check the board's PSRAM type and build settings. A low PSRAM
percentage is normal when most allocations fit in internal RAM.

## Wireless updates and restart

OTA starts locked. Select **Open administration** on the dashboard or visit
`http://<device-ip>/ota-admin/`. Sign in as `ota-admin`.

1. Choose **5 minutes**, **30 minutes** or **1 hour** and click **Unlock OTA**.
   Unlocking again replaces the current timer. **Indefinite** requires
   confirmation and has no automatic timeout.
2. Check the countdown. **Checking** means the page is waiting for device
   confirmation. Use **Refresh status** if the reading appears stale.
3. Upload using the Arduino network port and `otaPassword`. After the board
   restarts, reload the dashboard and verify the new firmware and locked
   status. If you cancel the upload before it starts, select **Lock now**.

### Upload from a Linux terminal

With the board package and credentials configured above, build a fresh
application image. Replace the example IP with the address shown on your
dashboard. The uploader prompts for the firmware password.

```sh
board=esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi
ip=192.0.2.1
arduino-cli compile --fqbn "$board" --output-dir OTA-Build ControlCenterV2 &&
  python3 "$HOME/.arduino15/packages/esp32/hardware/esp32/4.0.0/tools/espota.py" \
    -i "$ip" -p 3232 -f OTA-Build/ControlCenterV2.ino.bin
```

Use the application `.ino.bin` for OTA. The merged image includes other
flash regions and is unsuitable for this upload.

### Restart without uploading

On the administration page, choose **Restart ESP32** and confirm. The
board disconnects briefly and locks OTA. Saved lighting settings remain
in NVS. If the dashboard opens before Wi-Fi reconnects, wait and reload.

### Physical and serial controls

Hold BOOT for two seconds while connected to Wi-Fi to allow updates for
five minutes. UART0 also accepts these commands at 115200 baud.

| UART0 command | Action |
| --- | --- |
| `?` | Show available commands |
| `U`, `L`, `H` | Unlock for 5, 30 or 60 minutes |
| `I` | Unlock indefinitely until locked, disconnected or restarted |
| `X` | Lock immediately |

If the network port is missing, check that OTA is unlocked and the board
is still connected. Run `arduino-cli board list` again. Lock OTA after use.

## Standalone examples

Each folder builds independently. Copy its own `Secrets.h.example` to
`Secrets.h` where present.

| Sketch | Purpose |
| --- | --- |
| [LightFlow](LightFlow/) | Test the RGB LED without Wi-Fi |
| [WiFiConnect](WiFiConnect/) | Check connectivity and memory |
| [SecureOTA](SecureOTA/) | Manage OTA via serial or the BOOT button |
| [ControlCenter](ControlCenter/) | Use the earlier dashboard with basic lighting controls |

## Development

Keep each feature in its own commit with its documentation and tests.
[GitHub Actions](.github/workflows/compile.yml) compiles all five sketches
using empty credential templates. Verify Wi-Fi, LED behavior and OTA on
hardware separately.

Run both dashboard simulations from the repository root with Node.js 18+
to check telemetry, usage meters, reconnection, the OTA countdown and
indefinite access confirmation.

```sh
node tests/telemetry.cjs
node tests/ota-admin.cjs
```

## License

[MIT License](LICENSE) © 2026 Qirisiti

# ESP32 Control Center

[![Compile ESP32 sketches](https://github.com/qirisiti/esp32-control-center/actions/workflows/compile.yml/badge.svg)](https://github.com/qirisiti/esp32-control-center/actions/workflows/compile.yml)

Control an ESP32-S3's RGB LED, watch Wi-Fi signal and memory use, and open a
timed window for wireless firmware updates. The board serves the dashboard
directly to a browser on your local network.

Start with [ControlCenterV2](ControlCenterV2/). It plots signal strength and
free RAM every second, shows uptime, CPU frequency and free PSRAM, and
supports rainbow, solid, breathing, pulse and off modes.

## Build and upload

The reference board uses **16 MB flash**, **8 MB OPI PSRAM** and an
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
network. Select **Solid Color**, choose a color and apply it to check the LED.

### Check lighting persistence

Select **Solid Color**, set a distinctive color and brightness, then click
**Apply lighting**. Restart the board without erasing flash and reload the
dashboard. The LED and controls should match your selection. OTA should be
locked. ControlCenterV2 saves changed lighting settings together in NVS.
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

### Storage and memory usage

The dashboard shows used bytes and percentages for the running firmware
slot, internal heap and PSRAM. On the reference board, the firmware limit
is 3 MiB per OTA slot. The 16 MiB flash also contains the other slot and
data partitions. The meters use capacities reported by the device.

## Wireless updates

OTA starts locked. Open `http://<device-ip>/ota-admin/` to choose an access
window, or hold BOOT for two seconds while connected to Wi-Fi for five
minutes of access. Use the Arduino network port for the upload.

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

## License

[MIT License](LICENSE) © 2026 Qirisiti

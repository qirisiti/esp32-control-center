# ESP32 Control Center

An ESP32-S3 web dashboard for RGB lighting, Wi-Fi signal and memory monitoring,
and time-limited over-the-air (OTA) firmware updates.

## Getting started

Start with **ControlCenterV2**. The tested configuration uses Arduino-ESP32
4.0.0, 16 MB flash, 8 MB OPI PSRAM and an addressable RGB LED on GPIO 48.
Check your board's pinout and memory configuration before uploading.

From the repository root, create a local configuration once.

```sh
cp -n ControlCenterV2/Secrets.h.example ControlCenterV2/Secrets.h
```

Edit the copy with your Wi-Fi credentials and three distinct passwords of at
least 16 characters each for firmware uploads, dashboard access and OTA
administration. Keep the configured header and generated binaries private.
The firmware contains the credentials.

Compile with Arduino CLI and the ESP32 core installed.

```sh
arduino-cli compile --fqbn esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi ControlCenterV2
```

For the first upload, select the matching board settings and serial port
in Arduino IDE. Monitor UART0 at 115200 baud for the device IP.

- Open `http://<device-ip>/` and sign in as `admin`.
- Open `http://<device-ip>/ota-admin/` as `ota-admin` to manage updates.
- OTA starts locked. Hold BOOT for two seconds while connected to Wi-Fi
  to open a five-minute window. Send `X` over serial to lock it again.

Use a trusted local network. The dashboard uses HTTP. Keep it off the
public internet.

## Other sketches

Each folder is a standalone Arduino sketch. Copy its own configuration
template as above if present.

| Sketch | Purpose |
| --- | --- |
| LightFlow | Test the RGB LED without Wi-Fi |
| WiFiConnect | Check connectivity and memory |
| SecureOTA | Manage OTA via serial or the BOOT button |
| ControlCenter | Earlier dashboard with lighting controls |

## Development

Keep each feature in its own commit with its documentation and tests.
Compile affected sketches before committing and record hardware checks
separately from build results.

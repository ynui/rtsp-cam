# rtsp-cam

ESP32-CAM firmware that serves a live RTSP/MJPEG stream over your local network. No cloud, no app, no account — point VLC or any media player at it.

Built on [Micro-RTSP](https://github.com/geeksville/Micro-RTSP) with the AI-Thinker OV2640 camera.

## Hardware

- ESP32-CAM board (AI-Thinker)
- 5V supply — the camera draws more than a weak USB port will give it
- USB-TTL adapter for flashing (GPIO0 to GND while booting)

## Setup

```sh
cp src/wifi_config.h.template src/wifi_config.h   # then fill in your SSID and password
pio run -t upload
pio device monitor
```

The serial log prints the stream address once it connects:

```
rtsp://<device-ip>:8554/mjpeg/1
```

The board also registers `esp32cam` as its DHCP hostname, so it's easy to find in your router's client list.

## Notes

- VGA (640×480) at roughly 5 fps — one frame every 200 ms
- PSRAM is required and enabled in `platformio.ini`
- GPIO4 (the onboard flash LED) blinks once when the stream is ready
- Uncomment the `espota` lines at the bottom of `platformio.ini` for OTA uploads

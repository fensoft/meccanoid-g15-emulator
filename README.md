# G15 Lab — ESP32-C6 emulator

The ESP32-C6-DevKitC-1 (8 MB) emulates a Meccanoid G15 over BLE. No external hardware is needed. The onboard LED mirrors the eyes. Wi-Fi is optional.

## Build and flash

Run from this folder with PlatformIO. Replace `COM16` with your USB port.

```powershell
pio run
pio run -t upload --upload-port COM16
pio device monitor --port COM16 --baud 115200
```

Send `?` over native USB for the IP address, portal status and BLE advertising state. On Linux or macOS, replace `USERPROFILE` with `HOME` in [platformio.ini](./platformio.ini).

## Wi-Fi dashboard

1. Join **G15-Lab** with password **Meccanoid15**.
2. Open the [dashboard](http://192.168.4.1/) or use the [captive portal](http://192.168.4.1/setup) to join your **2.4 GHz** network.
3. Switch back to your home Wi-Fi and open [g15-lab.local](http://g15-lab.local/) or the displayed IP.

The access point closes 90 seconds after connection. Press RESET to reopen it. Use a trusted network: the dashboard has no login, and setup uses HTTP.

## Test BLE

Open [the BLE test](./tests/ble.html) in Chrome or Edge, click **Test BLE connection** and select **MECCANOID A1B2C3**. The LED should turn blue for two seconds, then switch off. Only one BLE client can connect at a time.

The dashboard shows the last 32 frames. In manual mode, move the sliders or press a chest button to simulate input. The emulator does not perform speech, recording or autonomous motion.

See the [BLE protocol](./G15-BLE-PROTOCOL.md) for commands and [test frames](./G15-BLE-PROTOCOL.md#test-frames).

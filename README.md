# ESP32 BLE Environmental Sensing Node

A NimBLE GATT server prototype that publishes **simulated** temperature values, not readings from a physical sensor.

## BLE interface

| Attribute | Value |
|---|---|
| Device name | ESP32_Temp |
| Environmental Sensing Service | 0x181A |
| Temperature characteristic | 0x2A6E |
| Properties | Read, notify |
| Encoding | Signed 16-bit integer in hundredths of a degree Celsius |

A FreeRTOS task updates simulated readings from 20 to 35 °C in 0.5 °C steps, approximately every two seconds. The NimBLE host runs in its own task.

## Build and run

With the ESP-IDF environment activated, from the repository root:

```sh
idf.py set-target esp32
idf.py build
idf.py -p <PORT> flash monitor
```

Replace `<PORT>` with your serial port. Check the target and ESP-IDF component compatibility for your board. These are intended build steps; no fresh build or hardware validation is recorded here.

Enable NimBLE in the ESP-IDF Bluetooth configuration, then connect using a BLE scanner. Read or subscribe to the temperature characteristic.

## Next steps

Add physical sensor integration, check return codes, handle disconnect/re-advertising and validate the notification behavior with a client.

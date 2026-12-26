# SimpleBleSerial

A lightweight BLE serial-style library for ESP32 using the Arduino BLE API.

`SimpleBleSerial` exposes a `Stream`-compatible interface and uses the Nordic UART Service (NUS) UUID layout by default. It is designed for exchanging text and byte data between an ESP32 and a BLE client, such as a phone or computer.

> **Status:** The implementation shown here is intended for the ESP32 Arduino Core 3.x with the classic ESP32 BLE library (`BLEDevice.h`). It is not a NimBLE-based implementation.

## Features

- Nordic UART Service (NUS) UUIDs by default.
- BLE UART-style RX and TX characteristics.
- Arduino `Stream` interface:
  - `available()`
  - `read()`
  - `peek()`
  - `write()`
  - `flush()`
- Send text, integers, floats, and raw bytes.
- Receive data into an internal buffer.
- Connect and disconnect callbacks.
- Connection-state and connection-wait helpers.
- Standard BLE Battery Service (`0x180F`) with Battery Level (`0x2A19`).
- Configurable service and characteristic UUIDs.
- RX buffer protected with a FreeRTOS mutex.

## Requirements

- ESP32 board supported by the Arduino-ESP32 Core 3.x.
- Arduino IDE, PlatformIO, or another Arduino-compatible build environment.
- The classic ESP32 BLE library included with the Arduino-ESP32 core.

The library includes headers such as:

```cpp
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
```

No separate NimBLE library is required.

## Installation

1. Download or clone this repository.
2. Place the `SimpleBleSerial` folder in your Arduino libraries directory.
3. Restart the Arduino IDE if it was open.
4. Include the library in your sketch:

```cpp
#include <SimpleBleSerial.h>
```

A typical library layout is:

```text
SimpleBleSerial/
âââ src/
â   âââ SimpleBleSerial.h
â   âââ SimpleBleSerial.cpp
âââ library.properties
```

If the files are stored directly in the library root, adjust the include path/layout to match your project.

## Quick start

```cpp
#include <Arduino.h>
#include <SimpleBleSerial.h>

SimpleBleSerial ble;

void onBleConnect() {
    Serial.println("BLE client connected");
}

void onBleDisconnect() {
    Serial.println("BLE client disconnected");
}

void setup() {
    Serial.begin(115200);

    // Register callbacks before starting BLE.
    ble.onConnect(onBleConnect);
    ble.onDisconnect(onBleDisconnect);

    // Start the BLE peripheral and advertise as "FluidBLE".
    ble.begin("FluidBLE");

    ble.printUUID();
}

void loop() {
    // Forward received BLE bytes to the USB serial monitor.
    while (ble.available() > 0) {
        int value = ble.read();

        if (value >= 0) {
            Serial.write(static_cast<uint8_t>(value));
        }
    }

    // Send a message when a BLE client is connected.
    // Uncomment to send repeatedly (add your own interval/condition).
    // if (ble.isConnected()) {
    //     ble.sendText("Hello from ESP32");
    // }

    delay(2);
}
```

Connect to the device using a BLE UART-compatible client. The client must discover the service and subscribe to notifications on the TX characteristic to receive data from the ESP32.

## Default UUIDs

The library uses the Nordic UART Service UUID layout:

| Role | UUID | Direction |
|---|---|---|
| Service | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | Service |
| RX | `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | Client â ESP32 (Write / Write Without Response) |
| TX | `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | ESP32 â Client (Notify) |

The Battery Service is also created:

| Role | UUID |
|---|---|
| Battery Service | `0x180F` |
| Battery Level | `0x2A19` |

## API

### Initialization and configuration

```cpp
void begin(String deviceName = "MyBLEDevice");
void setName(String name);
void setUUID(String serviceUUID, String rxUUID, String txUUID);
```

Call `setUUID()` before `begin()`. The current implementation does not rebuild an already-started GATT server when UUIDs are changed.

Pass the device name to `begin()`. In the current implementation, calling `setName()` after initialization only updates the stored name; it does not rename the active BLE GAP device. Set the name before `begin()` or pass it directly to `begin()`.

### Advertising

```cpp
void startAdvertising();
void stopAdvertising();
```

Starts or stops BLE advertising. Advertising is restarted after a client disconnects.

### Connection state and callbacks

```cpp
bool isConnected();
bool waitForConnection(uint32_t timeout_ms = 0);

void onConnect(ConnectionCallback callback);
void onDisconnect(ConnectionCallback callback);
```

Register callbacks before `begin()`:

```cpp
ble.onConnect(onBleConnect);
ble.onDisconnect(onBleDisconnect);
ble.begin("MyBLEDevice");
```

`waitForConnection()` blocks until a client connects. A timeout of `0` means wait indefinitely. Avoid using an indefinite wait in code that must continue servicing other tasks.

### Sending data

```cpp
void sendText(const String& text);
void sendNumbers(int number);
void sendNumbers(float number);
void sendBytes(uint8_t byte);
void sendBytes(const uint8_t* array, size_t length);
```

Examples:

```cpp
ble.sendText("READY");
ble.sendNumbers(123);
ble.sendNumbers(3.14f);

const uint8_t payload[] = {0x10, 0x20, 0x30};
ble.sendBytes(payload, sizeof(payload));
```

The implementation splits outgoing data into 20-byte chunks. This is compatible with the default ATT MTU of 23 bytes, which leaves 20 bytes for the ATT notification payload. The current implementation does not negotiate a larger MTU or dynamically adapt the chunk size.

The receiver gets a byte stream in multiple notifications; it should not assume that one notification equals one complete message. Add delimiters, length fields, or another framing protocol if message boundaries matter.

### Receiving data

```cpp
String readText();
String readSpecifiedText(const String& keyword);
void clearBuffer();

int available() override;
int read() override;
int peek() override;
```

`readText()` returns all currently buffered data and clears the buffer.

`readSpecifiedText(keyword)` returns and clears the entire buffer if `keyword` occurs anywhere in it. If the keyword is not found, it returns an empty string and leaves the buffer unchanged.

The Stream methods allow byte-by-byte reading:

```cpp
while (ble.available() > 0) {
    int value = ble.read();

    if (value >= 0) {
        // Process the received byte.
    }
}
```

The RX buffer has a maximum capacity of 1024 bytes in the implementation described here. When it fills, the oldest data is discarded to make room for new data. Applications that require lossless reception should read the buffer frequently and implement flow control or acknowledgements.

### Battery level

```cpp
void setDeviceBatteryLevel(uint8_t level);
```

Sets the standard Battery Level characteristic. Values above `100` are clamped to `100`.

```cpp
ble.setDeviceBatteryLevel(85);
```

The value is readable by a connected BLE client. Notifications are sent when connected. A phone's operating system or BLE app decides whether and how to display this value; advertising the Battery Service does not guarantee a battery icon in every interface.

### Device address and diagnostics

```cpp
String getDeviceMacAddress();
int getRSSI();
void printUUID();
```

- `getDeviceMacAddress()` returns the BLE device address after initialization.
- `printUUID()` prints the configured UUIDs to the Arduino serial monitor.
- `getRSSI()` currently returns `-100` because a real peer RSSI read is not implemented. It must not be treated as a measured signal strength.

## Important notes and limitations

- This library is a BLE GATT peripheral, not Bluetooth Classic SPP.
- The phone/computer is the BLE central (client); the ESP32 is the BLE peripheral (server).
- TX uses notifications. The client must enable notifications on the TX characteristic.
- RX accepts both Write and Write Without Response.
- Outgoing data is split into 20-byte chunks with a short delay between notifications.
- There is no message framing built in. Define your own delimiter or packet format for structured messages.
- `flush()` is a no-op because BLE notifications do not have the same hardware transmit buffer semantics as a UART.
- `write()` returns the requested byte count even if no BLE client is connected. Check `isConnected()` when delivery matters.
- The current `setName()` implementation does not change the active device name after `begin()`.
- The current `getRSSI()` implementation is a placeholder.
- Do not destroy a `SimpleBleSerial` instance while BLE callbacks may still be active.

## Troubleshooting

### The device is not visible

- Check that `begin()` is called.
- Check that the ESP32 board supports BLE.
- Make sure another part of the sketch has not stopped advertising.
- Scan using a BLE scanner app, not a Bluetooth Classic serial terminal.

### The phone connects but receives no data

- Confirm that the client subscribed to notifications on the TX characteristic (`...0003...`).
- Confirm that `ble.isConnected()` returns `true`.
- Check that the client is connected to the expected service UUID.

### Data arrives in pieces

This is expected. BLE notifications carry packets, not application-level messages. Reassemble the byte stream on the client or add a delimiter/length-based framing protocol.

### Compilation errors involving BLE headers

Confirm that the selected board package is the Espressif Arduino-ESP32 Core 3.x and that the sketch is using the classic BLE headers bundled with that core. Do not mix classic BLE and NimBLE types in the same implementation.

## License

Add the license used by your project here before publishing or redistributing the library.

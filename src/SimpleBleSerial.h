
#ifndef SIMPLE_BLE_SERIAL_H
#define SIMPLE_BLE_SERIAL_H

#include <Arduino.h>
#include <Stream.h>

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

typedef void (*ConnectionCallback)(void);

class SimpleBleSerial : public Stream,
                        public BLEServerCallbacks,
                        public BLECharacteristicCallbacks {

public:
    SimpleBleSerial();
    ~SimpleBleSerial();

    // Inicjalizacja
    void begin(String deviceName = "MyBLEDevice");

    // Konfiguracja (najlepiej przed begin())
    void setName(String name);
    void setUUID(String serviceUUID, String rxUUID, String txUUID);

    // Advertising
    void startAdvertising();
    void stopAdvertising();

    // Narzędzia
    int getRSSI();
    void printUUID();

    // Callbacki użytkownika
    void onConnect(ConnectionCallback callback);
    void onDisconnect(ConnectionCallback callback);

    // Stan połączenia
    bool isConnected();

    // Wysyłanie
    void sendText(const String& text);
    void sendNumbers(int number);
    void sendNumbers(float number);
    void sendBytes(uint8_t byte);
    void sendBytes(const uint8_t* array, size_t length);

    // Odbieranie
    String readText();
    String readSpecifiedText(const String& keyword);

    // Dodatkowe funkcje
    String getDeviceMacAddress();
    void clearBuffer();
    void setDeviceBatteryLevel(uint8_t level);
    bool waitForConnection(uint32_t timeout_ms = 0);

    // Arduino Stream
    int available() override;
    int read() override;
    int peek() override;
    void flush() override;

    size_t write(uint8_t c) override;
    size_t write(const uint8_t* buffer, size_t size) override;

    // Callbacki BLE
    void onConnect(BLEServer* pServer) override;
    void onDisconnect(BLEServer* pServer) override;
    void onWrite(BLECharacteristic* pCharacteristic) override;

private:

    // BLE
    BLEServer* pServer = nullptr;
    BLEService* pService = nullptr;

    BLECharacteristic* pTxCharacteristic = nullptr;
    BLECharacteristic* pRxCharacteristic = nullptr;

    // Battery Service
    BLEService* pBatteryService = nullptr;
    BLECharacteristic* pBatteryCharacteristic = nullptr;

    // Konfiguracja
    String currentName;

    String SERVICE_UUID =
        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";

    String RX_UUID =
        "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";

    String TX_UUID =
        "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

    // Stan
    volatile bool deviceConnected = false;
    bool initialized = false;

    // Callbacki użytkownika
    ConnectionCallback connectCallback = nullptr;
    ConnectionCallback disconnectCallback = nullptr;

    // Bufor RX
    String rxBuffer = "";

    // Synchronizacja dostępu do bufora
    SemaphoreHandle_t rxMutex = nullptr;

    // Maksymalny rozmiar bufora RX
    static constexpr size_t RX_BUFFER_SIZE = 1024;

    // Rozmiar fragmentu TX przy domyślnym MTU 23
    static constexpr size_t BLE_CHUNK_SIZE = 20;

    // Funkcje wewnętrzne
    void processChunking(const uint8_t* buffer, size_t size);
    void appendToBuffer(const char* data, size_t size);

};

#endif // SIMPLE_BLE_SERIAL_H

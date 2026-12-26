
#include "SimpleBleSerial.h"

// ----------------------------------------------------
// Konstruktor / destruktor
// ----------------------------------------------------

SimpleBleSerial::SimpleBleSerial() {
}

SimpleBleSerial::~SimpleBleSerial() {
    // Nie niszczymy serwera BLE, ponieważ może nadal
    // obsługiwać callbacki z poziomu stosu Bluetooth.
}

// ----------------------------------------------------
// Inicjalizacja
// ----------------------------------------------------

void SimpleBleSerial::begin(String deviceName) {

    if (initialized) {
        return;
    }

    currentName = deviceName;

    // Mutex bufora RX
    if (rxMutex == nullptr) {
        rxMutex = xSemaphoreCreateMutex();
    }

    // Inicjalizacja BLE
    BLEDevice::init(currentName.c_str());

    pServer = BLEDevice::createServer();
    pServer->setCallbacks(this);

    // Nordic UART Service
    pService = pServer->createService(
        SERVICE_UUID.c_str()
    );

    // TX - ESP32 -> telefon
    pTxCharacteristic = pService->createCharacteristic(
        TX_UUID.c_str(),
        BLECharacteristic::PROPERTY_NOTIFY
    );

    pTxCharacteristic->addDescriptor(
        new BLE2902()
    );

    // RX - telefon -> ESP32
    pRxCharacteristic = pService->createCharacteristic(
        RX_UUID.c_str(),
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_WRITE_NR
    );

    pRxCharacteristic->setCallbacks(this);

    // Battery Service
    pBatteryService = pServer->createService(
        BLEUUID((uint16_t)0x180F)
    );

    pBatteryCharacteristic =
        pBatteryService->createCharacteristic(
            BLEUUID((uint16_t)0x2A19),
            BLECharacteristic::PROPERTY_READ |
            BLECharacteristic::PROPERTY_NOTIFY
        );

    pBatteryCharacteristic->addDescriptor(
        new BLE2902()
    );

    // Domyślny poziom baterii
    uint8_t batteryLevel = 100;

    pBatteryCharacteristic->setValue(
        &batteryLevel,
        1
    );

    // Uruchomienie usług
    pService->start();
    pBatteryService->start();

    initialized = true;

    startAdvertising();
}

// ----------------------------------------------------
// Konfiguracja
// ----------------------------------------------------

void SimpleBleSerial::setName(String name) {

    currentName = name;

    // Nazwę GAP ustawia się podczas BLEDevice::init().
    // Zmiana po inicjalizacji wymaga ponownej inicjalizacji BLE.
    if (initialized) {
        Serial.println(
            "[SimpleBleSerial] setName(): "
            "name will apply after next initialization."
        );
    }
}

void SimpleBleSerial::setUUID(
    String serviceUUID,
    String rxUUID,
    String txUUID
) {

    if (initialized) {
        Serial.println(
            "[SimpleBleSerial] setUUID(): "
            "call this before begin()."
        );

        return;
    }

    SERVICE_UUID = serviceUUID;
    RX_UUID = rxUUID;
    TX_UUID = txUUID;
}

// ----------------------------------------------------
// Advertising
// ----------------------------------------------------

void SimpleBleSerial::startAdvertising() {

    if (!initialized && pServer == nullptr) {
        return;
    }

    BLEAdvertising* pAdvertising =
        BLEDevice::getAdvertising();

    if (pAdvertising == nullptr) {
        return;
    }

    // Nordic UART Service
    pAdvertising->addServiceUUID(
        SERVICE_UUID.c_str()
    );

    // Battery Service
    pAdvertising->addServiceUUID(
        BLEUUID((uint16_t)0x180F)
    );

    pAdvertising->setScanResponse(true);

    // Parametr preferowanego połączenia
    pAdvertising->setMinPreferred(0x06);

    BLEDevice::startAdvertising();
}

void SimpleBleSerial::stopAdvertising() {

    if (pServer == nullptr) {
        return;
    }

    BLEDevice::getAdvertising()->stop();
}

// ----------------------------------------------------
// RSSI
// ----------------------------------------------------

int SimpleBleSerial::getRSSI() {

    if (!deviceConnected) {
        return -100;
    }

    // -100 oznacza brak dostępnego pomiaru.
    // Sam serwer BLE nie udostępnia tutaj synchronicznego
    // odczytu RSSI klienta.
    return -100;
}

// ----------------------------------------------------
// UUID
// ----------------------------------------------------

void SimpleBleSerial::printUUID() {

    Serial.println("=== BLE UUIDs ===");

    Serial.print("SERVICE: ");
    Serial.println(SERVICE_UUID);

    Serial.print("RX (W):  ");
    Serial.println(RX_UUID);

    Serial.print("TX (N):  ");
    Serial.println(TX_UUID);

    Serial.println("=================");
}

// ----------------------------------------------------
// Callbacki użytkownika
// ----------------------------------------------------

void SimpleBleSerial::onConnect(
    ConnectionCallback callback
) {
    connectCallback = callback;
}

void SimpleBleSerial::onDisconnect(
    ConnectionCallback callback
) {
    disconnectCallback = callback;
}

// ----------------------------------------------------
// Stan połączenia
// ----------------------------------------------------

bool SimpleBleSerial::isConnected() {
    return deviceConnected;
}

// ----------------------------------------------------
// Wysyłanie danych
// ----------------------------------------------------

void SimpleBleSerial::processChunking(
    const uint8_t* buffer,
    size_t size
) {

    if (!deviceConnected ||
        pTxCharacteristic == nullptr ||
        buffer == nullptr) {
        return;
    }

    size_t offset = 0;

    while (offset < size && deviceConnected) {

        // Pozostała liczba bajtów
        size_t remaining = size - offset;

        // Maksymalnie 20 bajtów przy domyślnym MTU 23
        size_t chunk =
            (remaining > BLE_CHUNK_SIZE)
            ? BLE_CHUNK_SIZE
            : remaining;

        pTxCharacteristic->setValue(
            (uint8_t*)&buffer[offset],
            chunk
        );

        pTxCharacteristic->notify();

        offset += chunk;

        // Margines dla stosu BLE
        delay(10);
    }
}

void SimpleBleSerial::sendText(
    const String& text
) {

    processChunking(
        (const uint8_t*)text.c_str(),
        text.length()
    );
}

void SimpleBleSerial::sendNumbers(int number) {

    String numStr = String(number);

    sendText(numStr);
}

void SimpleBleSerial::sendNumbers(float number) {

    // Zmień 2 na inną liczbę, jeśli chcesz
    // uzyskać inną precyzję dziesiętną.
    String numStr = String(number, 2);

    sendText(numStr);
}

void SimpleBleSerial::sendBytes(uint8_t byte) {

    if (!deviceConnected ||
        pTxCharacteristic == nullptr) {
        return;
    }

    pTxCharacteristic->setValue(&byte, 1);

    pTxCharacteristic->notify();

    delay(10);
}

void SimpleBleSerial::sendBytes(
    const uint8_t* array,
    size_t length
) {

    processChunking(array, length);
}

// ----------------------------------------------------
// Odbieranie danych
// ----------------------------------------------------

void SimpleBleSerial::appendToBuffer(
    const char* data,
    size_t size
) {

    if (data == nullptr || size == 0 || rxMutex == nullptr) {
        return;
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return;
    }

    // Jeśli dane są większe niż cały bufor,
    // zachowujemy tylko ich końcową część.
    if (size >= RX_BUFFER_SIZE) {

        rxBuffer = String(
            data + size - RX_BUFFER_SIZE
        );

    } else {

        size_t currentSize = rxBuffer.length();

        size_t totalSize = currentSize + size;

        // Usuwamy najstarsze dane, jeśli zabraknie miejsca.
        if (totalSize > RX_BUFFER_SIZE) {

            size_t overflow =
                totalSize - RX_BUFFER_SIZE;

            rxBuffer.remove(0, overflow);
        }

        rxBuffer.concat(data, size);
    }

    xSemaphoreGive(rxMutex);
}

String SimpleBleSerial::readText() {

    if (rxMutex == nullptr) {
        return "";
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return "";
    }

    String result = rxBuffer;

    rxBuffer = "";

    xSemaphoreGive(rxMutex);

    return result;
}

String SimpleBleSerial::readSpecifiedText(
    const String& keyword
) {

    if (rxMutex == nullptr) {
        return "";
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return "";
    }

    if (rxBuffer.indexOf(keyword) != -1) {

        String result = rxBuffer;

        rxBuffer = "";

        xSemaphoreGive(rxMutex);

        return result;
    }

    xSemaphoreGive(rxMutex);

    return "";
}

// ----------------------------------------------------
// Dodatkowe funkcje
// ----------------------------------------------------

String SimpleBleSerial::getDeviceMacAddress() {

    if (!initialized) {
        return "";
    }

    std::string mac =
        BLEDevice::getAddress().toString();

    return String(mac.c_str());
}

void SimpleBleSerial::clearBuffer() {

    if (rxMutex == nullptr) {
        return;
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return;
    }

    rxBuffer = "";

    xSemaphoreGive(rxMutex);
}

void SimpleBleSerial::setDeviceBatteryLevel(
    uint8_t level
) {

    if (level > 100) {
        level = 100;
    }

    if (pBatteryCharacteristic == nullptr) {
        return;
    }

    pBatteryCharacteristic->setValue(
        &level,
        1
    );

    if (deviceConnected) {
        pBatteryCharacteristic->notify();
    }
}

bool SimpleBleSerial::waitForConnection(
    uint32_t timeout_ms
) {

    uint32_t startTime = millis();

    while (!deviceConnected) {

        if (timeout_ms > 0 &&
            (millis() - startTime) >= timeout_ms) {
            return false;
        }

        delay(10);
    }

    return true;
}

// ----------------------------------------------------
// Arduino Stream
// ----------------------------------------------------

int SimpleBleSerial::available() {

    if (rxMutex == nullptr) {
        return 0;
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return 0;
    }

    int result = rxBuffer.length();

    xSemaphoreGive(rxMutex);

    return result;
}

int SimpleBleSerial::read() {

    if (rxMutex == nullptr) {
        return -1;
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return -1;
    }

    if (rxBuffer.length() == 0) {

        xSemaphoreGive(rxMutex);

        return -1;
    }

    uint8_t c = (uint8_t)rxBuffer[0];

    rxBuffer.remove(0, 1);

    xSemaphoreGive(rxMutex);

    return c;
}

int SimpleBleSerial::peek() {

    if (rxMutex == nullptr) {
        return -1;
    }

    if (xSemaphoreTake(rxMutex, portMAX_DELAY) != pdTRUE) {
        return -1;
    }

    if (rxBuffer.length() == 0) {

        xSemaphoreGive(rxMutex);

        return -1;
    }

    uint8_t c = (uint8_t)rxBuffer[0];

    xSemaphoreGive(rxMutex);

    return c;
}

void SimpleBleSerial::flush() {

    // BLE nie posiada odpowiednika
    // sprzętowego flush() z UART.
}

size_t SimpleBleSerial::write(uint8_t c) {

    sendBytes(c);

    return 1;
}

size_t SimpleBleSerial::write(
    const uint8_t* buffer,
    size_t size
) {

    processChunking(buffer, size);

    return size;
}

// ----------------------------------------------------
// Callbacki BLE
// ----------------------------------------------------

void SimpleBleSerial::onConnect(
    BLEServer* pServer
) {

    deviceConnected = true;

    if (connectCallback != nullptr) {
        connectCallback();
    }
}

void SimpleBleSerial::onDisconnect(
    BLEServer* pServer
) {

    deviceConnected = false;

    if (disconnectCallback != nullptr) {
        disconnectCallback();
    }

    // Ponowne uruchomienie reklamowania
    startAdvertising();
}

void SimpleBleSerial::onWrite(
    BLECharacteristic* pCharacteristic
) {

    std::string rxValue =
        pCharacteristic->getValue();

    if (!rxValue.empty()) {

        appendToBuffer(
            rxValue.data(),
            rxValue.length()
        );
    }
}

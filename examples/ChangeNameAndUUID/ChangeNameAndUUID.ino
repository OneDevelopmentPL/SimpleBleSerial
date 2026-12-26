#include <SimpleBleSerial.h>

SimpleBleSerial ble;

// Przykładowe własne UUID. Każdy identyfikator musi być poprawnym UUID.
constexpr char SERVICE_UUID[] = "12345678-1234-1234-1234-123456789000";
constexpr char RX_UUID[]      = "12345678-1234-1234-1234-123456789001";
constexpr char TX_UUID[]      = "12345678-1234-1234-1234-123456789002";

void setup() {
    Serial.begin(115200);

    // Ustaw UUID przed begin(), ponieważ usługi i charakterystyki
    // są tworzone podczas inicjalizacji BLE.
    ble.setUUID(SERVICE_UUID, RX_UUID, TX_UUID);

    // Ustaw nazwę urządzenia przed uruchomieniem BLE.
    ble.setName("MyCustomESP32");

    // begin() uruchamia serwer BLE i rozpoczyna reklamowanie.
    ble.begin("MyCustomESP32");

    Serial.println("BLE started with custom name and UUIDs.");
}

void loop() {
    if (ble.available() > 0) {
        const String received = ble.readText();

        if (received.length() > 0) {
            Serial.print("Received: ");
            Serial.println(received);
            ble.sendText("Received your message.");
        }
    }
}

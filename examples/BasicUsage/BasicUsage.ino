#include <SimpleBleSerial.h>

SimpleBleSerial ble;

void setup() {
    Serial.begin(115200);

    // Uruchom BLE z domyślną nazwą i UUID Nordic UART Service.
    ble.begin("SimpleBleSerial");

    Serial.println("BLE ready. Connect and send text.");
}

void loop() {
    // Odczyt danych z BLE przez interfejs Stream.
    while (ble.available() > 0) {
        const int incoming = ble.read();

        if (incoming >= 0) {
            Serial.write(static_cast<uint8_t>(incoming));

            // Odeslij odebrany znak do urządzenia BLE.
            ble.write(static_cast<uint8_t>(incoming));
        }
    }

    // Przykładowa wiadomość wysyłana co kilka sekund.
    static uint32_t lastSend = 0;
    if (millis() - lastSend >= 5000) {
        lastSend = millis();

        if (ble.isConnected()) {
            ble.sendText("Hello from ESP32!");
        }
    }
}

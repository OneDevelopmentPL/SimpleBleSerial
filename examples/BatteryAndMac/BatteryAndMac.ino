#include <SimpleBleSerial.h>

SimpleBleSerial ble;

void setup() {
    Serial.begin(115200);
    ble.begin("SimpleBleSerial_Info");

    // Wyświetl adres MAC urządzenia ESP32.
    const String macAddress = ble.getDeviceMacAddress();
    Serial.print("ESP32 MAC: ");
    Serial.println(macAddress);

    // Ustaw przykładowy poziom baterii (0-100%).
    // Zmień tę wartość na odczyt z własnego układu pomiarowego.
    ble.setDeviceBatteryLevel(85);

    ble.sendText("Device information ready.");
}

void loop() {
    // Przykładowa aktualizacja poziomu baterii.
    // W prawdziwym projekcie podstaw tu wynik pomiaru baterii.
    static uint32_t lastUpdate = 0;

    if (millis() - lastUpdate >= 30000) {
        lastUpdate = millis();

        constexpr uint8_t batteryLevel = 85; // Zmień na aktualny pomiar.
        ble.setDeviceBatteryLevel(batteryLevel);

        if (ble.isConnected()) {
            ble.sendText("Battery level updated.");
        }
    }
}

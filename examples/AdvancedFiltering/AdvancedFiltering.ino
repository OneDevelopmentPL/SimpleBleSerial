#include <SimpleBleSerial.h>

SimpleBleSerial ble;

String commandBuffer;
constexpr size_t MAX_COMMAND_LENGTH = 80;

void processCommand(const String& command) {
    // Filtruj puste wiadomości.
    if (command.length() == 0) {
        return;
    }

    // Przykładowe dozwolone komendy.
    if (command == "PING") {
        ble.sendText("PONG");
    }
    else if (command == "STATUS") {
        ble.sendText(ble.isConnected() ? "CONNECTED" : "DISCONNECTED");
    }
    else if (command == "HELP") {
        ble.sendText("Commands: PING, STATUS, HELP");
    }
    else {
        // Nieznane komendy są odrzucane.
        ble.sendText("ERROR: UNKNOWN COMMAND");
    }
}

void setup() {
    Serial.begin(115200);
    ble.begin("SimpleBleSerial_Filter");
    commandBuffer.reserve(MAX_COMMAND_LENGTH);
    Serial.println("Send PING, STATUS or HELP over BLE.");
}

void loop() {
    while (ble.available() > 0) {
        const int value = ble.read();
        if (value < 0) {
            break;
        }

        const char character = static_cast<char>(value);

        // CR i LF kończą komendę. Obsługuje też CRLF.
        if (character == '\r' || character == '\n') {
            if (commandBuffer.length() > 0) {
                commandBuffer.trim();
                commandBuffer.toUpperCase();
                processCommand(commandBuffer);
                commandBuffer = "";
            }
            continue;
        }

        // Odrzucaj znaki spoza drukowalnego ASCII.
        if (character < 32 || character > 126) {
            continue;
        }

        // Ogranicz długość wejścia, aby bufor nie rósł bez końca.
        if (commandBuffer.length() < MAX_COMMAND_LENGTH) {
            commandBuffer += character;
        } else {
            commandBuffer = "";
            ble.sendText("ERROR: COMMAND TOO LONG");
        }
    }
}

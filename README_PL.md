# SimpleBleSerial

Lekka biblioteka do komunikacji szeregowej przez BLE dla ESP32, wykorzystujÄca Arduino BLE API.

`SimpleBleSerial` udostÄpnia interfejs zgodny z `Stream` i domyĹlnie korzysta z ukĹadu UUID usĹugi Nordic UART Service (NUS). Biblioteka sĹuĹźy do przesyĹania tekstu i bajtĂłw miÄdzy ESP32 a klientem BLE, np. telefonem lub komputerem.

> **Status:** Implementacja opisana w tym README jest przeznaczona dla ESP32 Arduino Core 3.x i klasycznej biblioteki BLE (`BLEDevice.h`). Nie jest to implementacja oparta na NimBLE.

## Funkcje

- DomyĹlne UUID Nordic UART Service (NUS).
- Charakterystyki BLE RX i TX dziaĹajÄce jak wirtualny port szeregowy.
- Interfejs Arduino `Stream`:
  - `available()`
  - `read()`
  - `peek()`
  - `write()`
  - `flush()`
- WysyĹanie tekstu, liczb caĹkowitych, liczb zmiennoprzecinkowych i surowych bajtĂłw.
- Odbieranie danych do wewnÄtrznego bufora.
- Callbacki poĹÄczenia i rozĹÄczenia.
- Sprawdzanie stanu poĹÄczenia i oczekiwanie na poĹÄczenie.
- Standardowa usĹuga baterii BLE (`0x180F`) z poziomem baterii (`0x2A19`).
- MoĹźliwoĹÄ konfiguracji UUID usĹugi i charakterystyk.
- Ochrona bufora RX za pomocÄ mutexa FreeRTOS.

## Wymagania

- PĹytka ESP32 obsĹugiwana przez Arduino-ESP32 Core 3.x.
- Arduino IDE, PlatformIO lub inne Ĺrodowisko zgodne z Arduino.
- Klasyczna biblioteka ESP32 BLE doĹÄczona do Arduino-ESP32 Core.

Biblioteka korzysta m.in. z nagĹĂłwkĂłw:

```cpp
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
```

Nie jest wymagana osobna biblioteka NimBLE.

## Instalacja

1. Pobierz lub sklonuj repozytorium.
2. UmieĹÄ folder `SimpleBleSerial` w katalogu bibliotek Arduino.
3. JeĹli Arduino IDE byĹo uruchomione, uruchom je ponownie.
4. Dodaj bibliotekÄ do programu:

```cpp
#include <SimpleBleSerial.h>
```

PrzykĹadowa struktura biblioteki:

```text
SimpleBleSerial/
âââ src/
â   âââ SimpleBleSerial.h
â   âââ SimpleBleSerial.cpp
âââ library.properties
```

JeĹźeli pliki znajdujÄ siÄ bezpoĹrednio w katalogu gĹĂłwnym biblioteki, dostosuj ukĹad katalogĂłw lub ĹcieĹźkÄ doĹÄczania do swojego projektu.

## Szybki start

```cpp
#include <Arduino.h>
#include <SimpleBleSerial.h>

SimpleBleSerial ble;

void onBleConnect() {
    Serial.println("Klient BLE polaczony");
}

void onBleDisconnect() {
    Serial.println("Klient BLE rozlaczony");
}

void setup() {
    Serial.begin(115200);

    // Rejestracja callbackĂłw przed uruchomieniem BLE.
    ble.onConnect(onBleConnect);
    ble.onDisconnect(onBleDisconnect);

    // Uruchomienie urzÄdzenia BLE o nazwie "FluidBLE".
    ble.begin("FluidBLE");

    ble.printUUID();
}

void loop() {
    // Przekazywanie odebranych bajtĂłw BLE do monitora portu szeregowego.
    while (ble.available() > 0) {
        int value = ble.read();

        if (value >= 0) {
            Serial.write(static_cast<uint8_t>(value));
        }
    }

    // PrzykĹadowe wysyĹanie wiadomoĹci po poĹÄczeniu klienta BLE.
    // Odkomentuj, aby wysyĹaÄ jÄ wielokrotnie (dodaj wĹasny interwaĹ/warunek).
    // if (ble.isConnected()) {
    //     ble.sendText("Hello from ESP32");
    // }

    delay(2);
}
```

PoĹÄcz siÄ z urzÄdzeniem za pomocÄ aplikacji obsĹugujÄcej BLE UART. Aplikacja musi odnaleĹşÄ usĹugÄ i wĹÄczyÄ powiadomienia (notifications) na charakterystyce TX, aby odbieraÄ dane z ESP32.

## DomyĹlne UUID

Biblioteka domyĹlnie korzysta z ukĹadu UUID Nordic UART Service:

| Rola | UUID | Kierunek |
|---|---|---|
| UsĹuga | `6E400001-B5A3-F393-E0A9-E50E24DCCA9E` | UsĹuga |
| RX | `6E400002-B5A3-F393-E0A9-E50E24DCCA9E` | Klient â ESP32 (Write / Write Without Response) |
| TX | `6E400003-B5A3-F393-E0A9-E50E24DCCA9E` | ESP32 â klient (Notify) |

Tworzona jest rĂłwnieĹź usĹuga baterii:

| Rola | UUID |
|---|---|
| Battery Service | `0x180F` |
| Battery Level | `0x2A19` |

## API

### Inicjalizacja i konfiguracja

```cpp
void begin(String deviceName = "MyBLEDevice");
void setName(String name);
void setUUID(String serviceUUID, String rxUUID, String txUUID);
```

WywoĹaj `setUUID()` przed `begin()`. Obecna implementacja nie przebudowuje uruchomionego serwera GATT po zmianie UUID.

NazwÄ urzÄdzenia przekaĹź do `begin()`. W obecnej implementacji wywoĹanie `setName()` po inicjalizacji jedynie zmienia zapisanÄ nazwÄ â nie zmienia aktywnej nazwy BLE GAP. Ustaw nazwÄ przed `begin()` albo przekaĹź jÄ bezpoĹrednio do `begin()`.

### Reklamowanie BLE (advertising)

```cpp
void startAdvertising();
void stopAdvertising();
```

Uruchamia lub zatrzymuje reklamowanie BLE. Po rozĹÄczeniu klienta reklamowanie jest uruchamiane ponownie.

### Stan poĹÄczenia i callbacki

```cpp
bool isConnected();
bool waitForConnection(uint32_t timeout_ms = 0);

void onConnect(ConnectionCallback callback);
void onDisconnect(ConnectionCallback callback);
```

Zarejestruj callbacki przed `begin()`:

```cpp
ble.onConnect(onBleConnect);
ble.onDisconnect(onBleDisconnect);
ble.begin("MyBLEDevice");
```

`waitForConnection()` blokuje wykonywanie programu do momentu poĹÄczenia klienta. Timeout rĂłwny `0` oznacza oczekiwanie bez limitu czasu. Nie uĹźywaj nieskoĹczonego oczekiwania w kodzie, ktĂłry musi w tym czasie obsĹugiwaÄ inne zadania.

### WysyĹanie danych

```cpp
void sendText(const String& text);
void sendNumbers(int number);
void sendNumbers(float number);
void sendBytes(uint8_t byte);
void sendBytes(const uint8_t* array, size_t length);
```

PrzykĹady:

```cpp
ble.sendText("READY");
ble.sendNumbers(123);
ble.sendNumbers(3.14f);

const uint8_t payload[] = {0x10, 0x20, 0x30};
ble.sendBytes(payload, sizeof(payload));
```

Implementacja dzieli wysyĹane dane na fragmenty po 20 bajtĂłw. Jest to zgodne z domyĹlnym ATT MTU rĂłwnym 23 bajty, z ktĂłrego 20 bajtĂłw pozostaje na dane powiadomienia ATT. Obecna implementacja nie negocjuje wiÄkszego MTU ani nie dostosowuje dynamicznie rozmiaru fragmentĂłw.

Odbiornik otrzymuje strumieĹ bajtĂłw w wielu powiadomieniach. Nie naleĹźy zakĹadaÄ, Ĺźe jedno powiadomienie zawiera jednÄ kompletnÄ wiadomoĹÄ. JeĹźeli granice wiadomoĹci majÄ znaczenie, zastosuj separator, pole dĹugoĹci lub inny format ramek.

### Odbieranie danych

```cpp
String readText();
String readSpecifiedText(const String& keyword);
void clearBuffer();

int available() override;
int read() override;
int peek() override;
```

`readText()` zwraca wszystkie aktualnie zbuforowane dane i czyĹci bufor.

`readSpecifiedText(keyword)` zwraca i czyĹci caĹy bufor, jeĹźeli `keyword` wystÄpuje w jego zawartoĹci. JeĹli sĹowo kluczowe nie zostanie znalezione, funkcja zwraca pusty tekst i pozostawia bufor bez zmian.

Metody `Stream` umoĹźliwiajÄ odczyt bajt po bajcie:

```cpp
while (ble.available() > 0) {
    int value = ble.read();

    if (value >= 0) {
        // Przetwarzanie odebranego bajtu.
    }
}
```

Bufor RX ma w opisanej implementacji maksymalnÄ pojemnoĹÄ 1024 bajtĂłw. Po jego zapeĹnieniu najstarsze dane sÄ usuwane, aby zrobiÄ miejsce na nowe. JeĹli aplikacja wymaga bezstratnego odbioru, naleĹźy regularnie odczytywaÄ bufor i zaimplementowaÄ kontrolÄ przepĹywu lub potwierdzanie odbioru.

### Poziom baterii

```cpp
void setDeviceBatteryLevel(uint8_t level);
```

Ustawia standardowÄ charakterystykÄ Battery Level. WartoĹci wiÄksze niĹź `100` sÄ ograniczane do `100`.

```cpp
ble.setDeviceBatteryLevel(85);
```

Poziom baterii moĹźna odczytaÄ przez klienta BLE. Powiadomienia sÄ wysyĹane, gdy urzÄdzenie jest poĹÄczone. System telefonu lub aplikacja BLE decyduje, czy i w jaki sposĂłb wyĹwietli tÄ wartoĹÄ â samo reklamowanie usĹugi baterii nie gwarantuje wyĹwietlenia ikony baterii w kaĹźdym interfejsie.

### Adres urzÄdzenia i diagnostyka

```cpp
String getDeviceMacAddress();
int getRSSI();
void printUUID();
```

- `getDeviceMacAddress()` zwraca adres BLE urzÄdzenia po inicjalizacji.
- `printUUID()` wypisuje skonfigurowane UUID w monitorze portu szeregowego Arduino.
- `getRSSI()` obecnie zwraca `-100`, poniewaĹź rzeczywisty odczyt RSSI klienta nie zostaĹ zaimplementowany. Nie naleĹźy traktowaÄ tej wartoĹci jako zmierzonej siĹy sygnaĹu.

## WaĹźne informacje i ograniczenia

- Biblioteka dziaĹa jako urzÄdzenie peryferyjne BLE GATT, a nie Bluetooth Classic SPP.
- Telefon lub komputer peĹni rolÄ centrali BLE (klienta), a ESP32 rolÄ urzÄdzenia peryferyjnego (serwera).
- TX korzysta z powiadomieĹ. Klient musi wĹÄczyÄ notifications na charakterystyce TX.
- RX obsĹuguje zarĂłwno Write, jak i Write Without Response.
- WysyĹane dane sÄ dzielone na fragmenty po 20 bajtĂłw, z krĂłtkim opĂłĹşnieniem miÄdzy powiadomieniami.
- Biblioteka nie implementuje wĹasnego formatu ramek. Dla uporzÄdkowanych wiadomoĹci zdefiniuj separator lub format oparty na dĹugoĹci.
- `flush()` nic nie robi, poniewaĹź BLE nie ma takiego samego sprzÄtowego bufora nadawczego jak UART.
- `write()` zwraca liczbÄ ĹźÄdanych bajtĂłw nawet wtedy, gdy Ĺźaden klient BLE nie jest poĹÄczony. JeĹli dostarczenie danych ma znaczenie, sprawdĹş `isConnected()`.
- Obecna implementacja `setName()` nie zmienia aktywnej nazwy urzÄdzenia po wywoĹaniu `begin()`.
- Obecna implementacja `getRSSI()` jest atrapÄ.
- Nie niszcz obiektu `SimpleBleSerial`, gdy callbacki BLE mogÄ byÄ nadal wykonywane.

## RozwiÄzywanie problemĂłw

### UrzÄdzenie nie jest widoczne

- SprawdĹş, czy wywoĹano `begin()`.
- Upewnij siÄ, Ĺźe pĹytka ESP32 obsĹuguje BLE.
- SprawdĹş, czy inna czÄĹÄ programu nie zatrzymaĹa reklamowania.
- UĹźyj skanera BLE, a nie terminala Bluetooth Classic.

### Telefon ĹÄczy siÄ, ale nie odbiera danych

- SprawdĹş, czy klient wĹÄczyĹ notifications na charakterystyce TX (`...0003...`).
- SprawdĹş, czy `ble.isConnected()` zwraca `true`.
- Upewnij siÄ, Ĺźe klient ĹÄczy siÄ z wĹaĹciwym UUID usĹugi.

### Dane przychodzÄ we fragmentach

To normalne. Powiadomienia BLE przenoszÄ pakiety, a nie kompletne wiadomoĹci aplikacyjne. PoĹÄcz strumieĹ bajtĂłw po stronie klienta lub dodaj wĹasny format ramek oparty na separatorze albo dĹugoĹci.

### BĹÄdy kompilacji dotyczÄce nagĹĂłwkĂłw BLE

Upewnij siÄ, Ĺźe wybrany pakiet pĹytek to Espressif Arduino-ESP32 Core 3.x i Ĺźe program korzysta z klasycznych nagĹĂłwkĂłw BLE doĹÄczonych do tego pakietu. Nie mieszaj typĂłw klasycznego BLE i NimBLE w jednej implementacji.

## Licencja

Przed publikacjÄ lub redystrybucjÄ biblioteki dodaj tutaj licencjÄ wybranÄ dla projektu.

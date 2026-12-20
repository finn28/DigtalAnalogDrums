# Digital Analog Drums – Live Test

Firmware für Raspberry Pi Pico 2 (RP2350), Pico SDK 2.x / C++17.
Basis: bisheriger erfolgreicher Sound-Test. Unverändert: DAC8568-Treiber, GPIOs, Startspannungen in test_config.h, SPI0/SPI1 und Software-SPI für U9, J17-Korrektur. Kein PIO- oder DMA-Umbau.

## Schnellstart

1. **Hardware zunächst spannungsfrei prüfen.** ESP32 und andere aktive Treiber von den Trigger-, Schalter- und UART-Leitungen trennen. Der RP2350 erzeugt beim Test selbst Trigger und Schalterzustände.
2. Am besten den bereits funktionierenden VS-Code-Projektordner kopieren. Aus diesem ZIP main.cpp, live_control.h übernehmen und den bestehenden test_config.h, board_config.h, DAC-Treiber und pico_sdk_import.cmake behalten, falls du sie bereits angepasst hast. Insbesondere deine J17-Zuordnung und JP1/JP2-Konfiguration beibehalten.
3. In der CMakeLists.txt des bestehenden Projekts USB-stdio aktivieren, UART-stdio deaktivieren, Hardware-UART verlinken. Bei unverändertem Zielnamen drum_dac_test:
   ```cmake
   target_link_libraries(drum_dac_test PRIVATE pico_stdlib hardware_spi hardware_uart)
   pico_enable_stdio_usb(drum_dac_test 1)
   pico_enable_stdio_uart(drum_dac_test 0)
   target_compile_definitions(drum_dac_test PRIVATE
       PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=0
       PICO_STDIO_USB_STDOUT_TIMEOUT_US=10000)
   ```
   Die vorhandene target_link_libraries-Zeile ersetzen, nicht die SDK-Einrichtung löschen. Alternativ ist das komplette Projekt in diesem ZIP enthalten. CMake-Option DAC3_SHARED_SPI1 aus dem funktionierenden Projekt beibehalten.
4. In VS Code wie bisher kompilieren und drum_dac_test.uf2 über einen elektrisch sicheren Programmierweg übertragen. Ohne ARM-SDK-Build in dieser Umgebung wird keine fertige UF2 mitgeliefert.
5. Mit extern versorgter Platine läuft der Test auch ohne PC: standardmäßig FM Drum alle 5 s; Startwerte wie in test_config.h (bzw. deinem übernommenen, angepassten Header).
6. USB oder UART verbinden, Drum-Panel starten oder serielles Terminal verwenden. Erst Audiopegel mit Oszilloskop prüfen; Interface/Verstärker leise einstellen.

## Elektrisch sicher verbinden

**USB:** Der Pico 2 hat eine Diode von USB-VBUS nach VSYS, das auf deinem Controller direkt mit der 3,3-V-Schiene verbunden ist. Ein normales Kabel kann daher die 3,3-V-Schiene gefährlich anheben.
Für den provisorischen Datenanschluss nur die VBUS-Leitung des Kabels unterbrechen und beide Enden isolieren; D+, D−, GND und den Schirm beibehalten. Vor Anschluss Durchgang von D+/D−/GND und fehlenden Durchgang auf VBUS sowie keine Kurzschlüsse prüfen, zunächst ohne PC und spannungsfrei. Dann die Platinen mit den vorgesehenen stabilen Versorgungen versorgen, erst danach USB anschließen. USB vor Abschalten trennen. Ob der Host mit getrenntem VBUS enumeriert, muss praktisch geprüft werden; insbesondere der BOOTSEL-Modus ist damit nicht garantiert. Das Kabel ist keine galvanische Trennung. Bei Problemen nicht VBUS wieder verbinden, sondern UART bzw. einen sicheren SWD-Zugang nutzen. Dauerhaft ist eine fachgerechte Entkopplung von VSYS sinnvoll.
Kein offenes 230-V-Netzteil berühren; Ersttests nur mit getrennter, geeigneter Kleinspannungsversorgung. 
Offizielle Pico-2-Dokumentation: https://datasheets.raspberrypi.com/pico/pico-2-datasheet.pdf (Powering Pico 2).

**UART:** USB-TTL-Adapter mit 3,3-V-Signalpegeln (kein RS232, keine 5-V-Logik). Externe Versorgung des Controllers, Adapter-VCC nicht anschließen. UART0 115200 baud, 8N1, kein Hardware-Flowcontrol.
| Adapter | Controller J3 | Pico |
|---|---|---|
| TX | Pin 1 RX | GP1 |
| RX | Pin 3 TX | GP0 |
| GND | Pin 5 oder 6 | GND |
| VCC | NICHT verbinden | — |

J3 Pin 2/4 sind Versorgung, nicht die UART-Datenleitungen. ESP32 nicht gleichzeitig als aktiven Treiber anschließen. USB-CDC und UART benutzen getrennte Zeilenpuffer und antworten am jeweiligen Eingang; beide teilen sich dieselben Sollwerte. Immer eine Bedienoberfläche gleichzeitig nutzen, damit sich Änderungen nicht gegenseitig überschreiben. USB braucht ebenfalls eine gemeinsame Masse und einen sicheren Versorgungsaufbau.

## Grafisches PC-Programm

Python 3 installieren, im entpackten Projektordner im Terminal (Windows gegebenenfalls `py` statt `python`):

```sh
python -m pip install -r requirements.txt
python drum_panel.py
```

Tkinter ist bei der normalen Windows-Python-Installation üblicherweise enthalten; Linux benötigt gegebenenfalls python3-tk. 
COM-Port auswählen (USB CDC des Pico oder USB-TTL-Adapter), Verbinden. Bei Verbindung wird list abgefragt. Für jeden Parameter gibt es Regler und Zahlenfeld in Volt. Regler beim Loslassen oder mit Set V übertragen, keine unkontrollierte Datenflut. Rechte Spalte = zuletzt gemeldeter **Sollwert**, keine Messung. Nach Wahl/Wechsel einer Drum können die VCA-Sollwerte veraltet sein; mit Werte lesen aktualisieren. Im Log stehen Antworten/Fehler.
Einzelschlag löst eine Drum aus; Auto triggert die ausgewählte Drum im Intervall; Alle spielt vier Trigger pro Drum; Stop beendet die automatische Triggerung, setzt vorhandene Analogwerte aber nicht zurück.
Die GUI fragt keine tatsächliche Audio- oder ADC-Messung ab. Der PC stellt nur die Sollwerte ein. Parameteränderungen bleiben im RAM, nach Neustart gelten wieder test_config.h. Startwerte setzt Parameter und beide Schalter auf die kompilierten Werte zurück (nicht Timing/Modus).

## Terminal (z.B. PuTTY, Tera Term, serieller Monitor)

USB-CDC oder UART auf 115200 / 8N1, Zeilenabschluss CR oder LF oder CRLF, lokales Echo bei Bedarf aktivieren. ASCII, Dezimalpunkt; bei UART/USB nicht mehrere Befehle gleichzeitig senden, jeweils END abwarten. Bei USB-CDC ist die eingestellte Baudrate nur eine Terminalkonvention.
| Befehl | Wirkung |
|---|---|
| help | Befehle |
| list | Alle 24 Parameter, Status |
| status | aktive Drum, Betriebsart, Intervall, Impuls, GP2, GP3 |
| set fm_pitch 1.8 | Spannung sofort ändern |
| set snare_decay 0.8 | Snare-Parameter einstellen |
| set dac21 1.8 | alternative Adressierung über DRUM-Netznummer, nicht Controller-Netznummer |
| get fm_pitch | letzten gewünschten und angewendeten Sollwert lesen |
| select snare | Snare freigeben, Automatik stoppen |
| hit | aktuelle Drum einmal triggern |
| hit hihat | Hi-Hat einmal triggern und auswählen |
| auto fm | FM Drum alle 5 s (oder eingestelltes Intervall) |
| auto all | FM/Snare/HiHat je 4 Hits (hits_per_drum in test_config.h) |
| stop | Automatik stoppen |
| interval 5000 | 250–60000 ms |
| pulse 5 | 1–100 ms HIGH-Puls |
| fm 0 / fm 1 | GP2 LOW/HIGH (HIGH = bisherige FM-aus-Stellung) |
| mode 0 / mode 1 | GP3 LOW/HIGH |
| defaults | Startparameter/Schalter laden |

Die Laufzeitlogik ist bewusst einfach, keine samplegenaue Triggerung: USB-Ausgabe, DAC-Updates und serieller Verkehr können den nominalen Zeitabstand leicht verschieben. Keine nachgeholten Triggerbursts. UART-RX wird interruptgesteuert gepuffert. Bei einem zu langen/ungültigen Befehl folgt ERR; Änderungen werden nicht akzeptiert. 
Antwortformat VALUE name requested applied dacN; beide Spannungen in Volt; inaktive Drums bleiben über ihre VCA-Leitung gedämpft, der Wunschwert wird gespeichert und bei Auswahl angewendet. STATUS drum modus interval_ms pulse_ms fm_switch mode_switch. Jeder verarbeitete Befehl endet mit END. 

## Zuordnung

Die Zahlen dac1–24 gelten wie im Sound-Test für die Drum-Netznamen. DAC1–5 sind auf dem Controller unbenutzt für die Drum-Platine. Drum-Netz 6 = HiHat Volume, 7 = Snare Volume, 8 = FM Volume. Bei J17 Pin-zu-Pin (test_config.h j17_pin_to_pin=true) werden diese auf Controller dac7, dac8, dac6 umgesetzt. Bei korrigierter Verkabelung false. DAC9–24 sind 1:1, siehe Namen in live_control.h. Trigger: FM GP9, Snare GP15, HiHat GP14. 
Output-VCA SSI2164: 0 V laut, 3.3 V stark gedämpft, Standard 0.33 V aktiv; VCA-Eingaben auf 0–3.3 V begrenzt, übrige DAC-Eingaben 0–5 V (keine Garantie, dass jede Kombination musikalisch sinnvoll ist). Die beiden anderen Drums werden stummgeschaltet, um die ausgewählte Stimme zu untersuchen. Nicht ausgewählte Voice-Parameter können dennoch verändert werden.
Software und Befehle funktionieren auch mit provisorisch gebrücktem U10, sofern bisherige DAC-Tests stabil waren.

## Tests

Host-C++-Tests in host_test.cpp, config_test.cpp und live_test.cpp prüfen Befehlsbildung, Mapping, Spannungsgrenzen, ungültige Werte, Befehlsparser, Auto/Stop, Einzeltrigger, Sequenz und Zeilenpuffer. Python-Syntax der GUI geprüft. Keine echte ARM-Kompilierung, keine tatsächliche USB/UART-Verbindung, kein GUI-Test mit physischer serieller Schnittstelle und kein Hardwaretest hier. 

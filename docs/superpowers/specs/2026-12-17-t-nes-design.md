# t-NES – NES-Emulator für den LilyGO T-Deck (Design)

Stand: 2026-12-17

> **Änderung nach 0.1.0 (Wunsch des Nutzers):** Alle Bildschirmtexte sind englisch. Die deutschen Texte unten
> (Hinweis, Menüs) gelten sinngemäß in der englischen Fassung.


## Absicht

Unterwegs NES-Spiele – vor allem Super Mario Bros., Zelda und Tetris – auf dem T-Deck spielen, und zwar richtig:
mit der eingebauten Tastatur als Gamepad, mehrere Tasten gleichzeitig gehalten (Laufen + Springen, Schwert +
Laufen). Die Firmware läuft als Slot unter T-Boot (`~/t-Boot`), genau wie t-64 (`~/t-64`), dessen bewährte
T-Deck-Teile sie übernimmt.

Erfolg = in T-Boot t-NES starten, Spiel aus der Liste wählen, mit WASD + K/L flüssig und mit Ton spielen,
Zelda-Spielstand bleibt erhalten, jederzeit einen Savestate anlegen/laden, zurück zu T-Boot ohne Aus-/Einschalten.

## Ziele

- NES-Emulation auf Basis des nofrendo-Kerns aus
  [derdacavga/Esp32-S3-nes-emulator-by-DSN](https://github.com/derdacavga/Esp32-S3-nes-emulator-by-DSN)
  (selbst ein Ableger von espressif/esp32-nesemu). Übernommen werden nur die Kern-Dateien (6502, PPU, APU, Mapper,
  ROM-Laden, `nesstate.c`/`libsnss.c`). Die Plattform-Schicht (`osd.cpp`, `tft_driver.h`, Splash-Bild `turning.h`,
  Menü) wird nicht übernommen, sondern neu geschrieben.
- Pflicht-Mapper: 0 (NROM – Super Mario Bros.) und 1 (MMC1 – Zelda, Tetris). Weitere Mapper, die nofrendo
  mitbringt, bleiben drin, werden aber nicht gezielt getestet.
- Bild: NES 256×240 1:1 mittig auf dem ST7789 (320×240), links/rechts je 32 px schwarz. Ziel volle
  Geschwindigkeit (60 Hz NTSC-Emulation). Wenn das Display nicht jeden Frame schafft, darf die *Darstellung*
  Frames auslassen, die *Emulation* (Spielgeschwindigkeit, Ton) nicht.
- Ton über I2S an den eingebauten MAX98357A, Lautstärke im Menü einstellbar.
- **Steuerung über die Tastatur** (Event-Modus der T-Keyboard-Firmware, Drücken *und* Loslassen, mehrere Tasten
  gleichzeitig). Standardbelegung:

  | NES | T-Deck-Taste |
  |---|---|
  | Steuerkreuz hoch/links/runter/rechts | W / A / S / D |
  | B | K |
  | A | L |
  | Start | Enter |
  | Select | rechte Shift |

- **Belegung im Einstellungs-Bildschirm änderbar:** NES-Taste wählen, dann die gewünschte T-Deck-Taste drücken.
  Jede der 35 Tasten (auch Shift, Sym, Alt, Space, Mikrofon-Taste) ist zulässig. Eine Taste kann nur einer
  NES-Funktion zugeordnet sein (wird sie neu vergeben, verliert die alte Funktion sie und ist „nicht belegt“ –
  der Bildschirm zeigt das an). „Standard wiederherstellen“ setzt die Tabelle oben. Gespeichert im NVS (unter T-Boot
  im Namespace `tbootNvsNamespace()`, sonst eigener Namespace), gilt für alle Spiele.
- **Tastatur-Firmware prüfen und Hinweis zeigen:** Beim Start wird die Firmware per Versionsabfrage `0x08` erkannt
  (Antwort `0xC3 <version>`, siehe `~/T-Keyboard_ESP32C3/docs/PROTOCOL.md`).
  - T-Keyboard mit Protokollversion ≥ 1 → Event-Modus `0x07`, kein Hinweis.
  - Alles andere (LilyGO-Original-Firmware, keine Antwort `0xC3`, Tastatur nicht gefunden) → Hinweis-Bildschirm vor
    der Spieleliste: „Alte/nicht kompatible Tastatur-Firmware erkannt. Für t-NES wird die T-Keyboard-Firmware
    benötigt: github.com/steitec/t-keyboard“ plus was erkannt wurde (z. B. „Original-Firmware“ / „keine Tastatur“).
    Weiter mit Klick. Danach Notbetrieb, siehe Rahmenbedingungen.
- Trackball nur für die Bedienung: Spieleliste (hoch/runter, links/rechts = Seite), Klick = starten, im Spiel öffnet
  ein Klick das Menü. Im Spiel wird der Trackball sonst ignoriert. Zusätzlich öffnet eine Tastenkombination das
  Menü auch ohne Trackball (Vorschlag: Alt + Backspace; nicht über die Belegung änderbar).
- Spieleliste: alle `*.nes` (Groß/Klein egal) im Ordner `/nes/` der SD-Karte, sortiert, Punktdateien ausgeblendet.
  Leerer/fehlender Ordner oder keine SD-Karte → klare Meldung statt Absturz.
- **Spielstand des Moduls (Batterie-SRAM, z. B. Zelda):** wird als `/nes/<name>.sav` gespeichert und beim Laden des
  Spiels wieder eingelesen. Geschrieben wird nicht nur beim Beenden (das gibt es auf dem Gerät praktisch nie),
  sondern einige Sekunden nachdem sich das SRAM geändert hat, beim Öffnen des Menüs, vor Reset, Ausschalten,
  Schlaf und „Zurück zu T-Boot“.
- **Savestates:** 4 Plätze pro Spiel, Dateien `/nes/<name>.ss0` … `.ss3` (Format SNSS von nofrendo). Im Menü
  „Speichern“ und „Laden“ mit Platzwahl; die Liste zeigt je Platz „leer“ oder „belegt“. Überschreiben eines
  belegten Platzes ohne Rückfrage (Klick = speichern), Laden eines leeren Platzes geht nicht.
- **Savestate und Batterie-Spielstand:** Ein Savestate ist eine vollständige Momentaufnahme, einschließlich des
  Batterie-SRAM (SNSS-SRAM-Block bleibt drin). Laden setzt also auch den normalen Spielstand zurück. Damit dabei
  nichts verloren geht, wird **vor jedem Laden** eines Savestates die vorhandene `/nes/<name>.sav` nach
  `/nes/<name>.sav.bak` kopiert (eine Sicherung, ältere `.sav.bak` wird überschrieben; ohne `.sav` keine Sicherung).
  Erst danach wird der Savestate geladen und das SRAM wie gewohnt in die `.sav` geschrieben. Zurückholen geht von
  Hand (Datei umbenennen), nicht über das Menü.
- **Uhrzeit für Savestates:** Jeder belegte Savestate-Platz zeigt Datum und Uhrzeit („Platz 2 – 17.12. 18:40“), und
  die Dateien bekommen den richtigen Zeitstempel auf der SD-Karte. Woher die Zeit kommt, in dieser Reihenfolge:
  1. **Von T-Boot übernommen:** T-Boot stellt die Uhr per NTP (`configTzTime`, Zeitzone `CET-1CEST,M3.5.0,M10.5.0/3`,
     `~/t-Boot/include/config.h`). Die Systemzeit des ESP32-S3 überlebt den Neustart in den Slot (RTC-Timer,
     nur nicht Einschalten/Stromverlust). Gilt als gültig, wenn das Jahr ≥ 2026 ist.
  2. **Selbst per WLAN mit den Zugangsdaten von T-Boot:** Ist die Zeit nicht gültig (z. B. Slot startete per
     Countdown, bevor T-Boot WLAN hatte), verbindet sich t-NES beim Start im Hintergrund mit dem WLAN aus T-Boots
     NVS-Namespace `tboot_wifi` (Schlüssel `ssid`, `pass`; wie t-SSH `src/net/Wifi.cpp`), holt die Zeit per NTP
     (`pool.ntp.org`, gleiche Zeitzone wie T-Boot) und schaltet WLAN danach wieder ganz ab (Treiber deinit, Speicher
     frei). Höchstens ~10 s, nur solange die Spieleliste offen ist; wird vorher ein Spiel gestartet, wird der
     Versuch abgebrochen – während der Emulation ist WLAN nie an. T-Boots WLAN-Schalter „WiFi on“ (`tboot`/`wifi`)
     wird beachtet: aus = kein Versuch.
  3. **Sonst keine Zeit:** Plätze zeigen nur „belegt“. Ohne T-Boot (eigenständig) gibt es keine WLAN-Daten und
     keine eigene WLAN-Einstellung.
- Einstellungen auch außerhalb des Spiels: Die Spieleliste hat einen Eintrag „Einstellungen“ (erreichbar auch ohne
  ROMs auf der Karte) mit Tastenbelegung, Lautstärke und – nur ohne T-Boot – Schlafzeit und Tastaturlicht-Stufe.
- In-Game-Menü (Spiel pausiert, Ton stumm): Weiter, Savestate speichern, Savestate laden, Lautstärke,
  Tastenbelegung, Reset, Spieleliste, Ausschalten, Zurück zu T-Boot (nur unter T-Boot).
- Schlaf nach Inaktivität wie t-64: Zeit aus T-Boot (`tbootSleepMinutes()`), ohne T-Boot aus den eigenen
  Einstellungen; Display + Tastaturlicht aus, Spiel pausiert, Klick weckt. Tastaturlicht-Stufe von T-Boot
  (`tbootKbLightLevel()`), wie in t-64.
- Eine App-Binärdatei für beide Betriebsarten: als T-Boot-Slot (SD-Installer oder Katalog) und eigenständig
  (eigene Partitionstabelle, App bei `0x10000`) – wie t-64.
- App-Beschreibung (`esp_app_desc_t`) mit Name `t-NES` und Version aus `git describe` (Skript `app_desc.py` aus t-64),
  damit T-Boot Name und Version anzeigt.
- Host-Tests (`pio test -e native`) für die hardwarefreie Logik: Tastenbelegung (Ereignis → NES-Bits, Neuvergabe,
  Standard), Spieleliste, Dateinamen für `.sav`/`.ssN`, Firmware-Erkennung aus den gelesenen Bytes, Menümodell.

## Nicht-Ziele

- Kein Spielen mit dem Trackball.
- Kein PAL-Timing (nofrendo emuliert NTSC; PAL-ROMs laufen ggf. zu schnell).
- Keine Skalierung/Streckung des Bildes, kein Touch, kein BLE, kein OTA. WLAN nur kurz beim Start für die
  Uhrzeit (siehe oben), keine eigene WLAN-Einstellung, keine anderen Netzfunktionen.
- Keine Pro-Spiel-Belegung (eine Belegung für alle Spiele).
- Kein Screenshot-Tool im ersten Schritt (spätere Erweiterung). Der ROM-Upload über USB (`scripts/nes_upload.py`, wie in t-64) ist doch dabei: auf Wunsch des Nutzers vorgezogen.
- Kein Eintrag im T-Boot-Katalog im ersten Schritt (eigener Schritt nach dem ersten Release).
- Keine Zip-Archive, kein FDS (Famicom Disk System).

## Anti-Ziele (Fehlschlag, auch wenn es technisch läuft)

- Tasten „kleben“ oder gehen verloren; gleichzeitiges Halten von Richtung + A + B funktioniert nicht zuverlässig.
- Spiel läuft hörbar/sichtbar zu langsam oder der Ton knackt dauerhaft.
- Zelda-Spielstand oder Savestate geht verloren, oder eine `.sav`/`.ssN`-Datei wird beim Schreiben beschädigt
  (Schreiben in Temp-Datei, dann umbenennen).
- Die Firmware verändert unter T-Boot otadata oder andere Slots (kein eigenes OTA).
- Man kommt aus einem Spiel nicht ohne Aus-/Einschalten heraus.
- Jemand startet t-NES mit alter Tastatur-Firmware und erfährt nicht, warum die Steuerung nicht geht.

## Rahmenbedingungen

- Hardware LilyGO T-Deck / T-Deck Plus: ESP32-S3, 16 MB Flash, 8 MB PSRAM. Pins wie in t-64 (`src/Config.h`,
  Abschnitt `BOARD_T_DECK`):
  - Power-Enable GPIO10 HIGH (Tastatur/Peripherie); LoRa-CS 9 HIGH halten
  - SPI-Bus **gemeinsam für Display und SD**: SCK 40, MISO 38, MOSI 41; TFT CS 12, DC 11, Backlight 42; SD CS 39
  - I2C SDA 18, SCL 8; Tastatur 0x55
  - Trackball hoch 3, runter 15, links 1, rechts 2, Klick 0 (Impulse, Klick = einzige echte Taste, Weck-Pin)
  - I2S MAX98357A: BCLK 7, WS 5, DOUT 6
  - Akku-ADC GPIO4, Teiler 2
- Display und SD-Karte teilen sich den SPI-Bus: jeder Zugriff muss serialisiert sein (t-64: `BusLock` in
  `src/fs/SDCardSPI.cpp`). nofrendo öffnet Dateien mit `fopen` (SRAM, Savestates) – diese Pfade müssen über das
  gemountete SD-VFS laufen und dürfen nicht mit einer laufenden Display-Übertragung kollidieren. Dateizugriffe
  passieren nur, während die Emulation pausiert ist oder über eine Stelle, die den Bus sperrt.
- T-Keyboard-Protokoll (`~/T-Keyboard_ESP32C3/docs/PROTOCOL.md`): kein Interrupt, Abfrage alle 5–15 ms; zwischen
  Schreiben und Lesen immer STOP; Event-Byte: Bit 7 = losgelassen, Bits 0–6 = Tastennummer + 1, `0x7F` = Überlauf
  (dann alle Tasten als losgelassen behandeln bzw. über Raw-Modus neu einlesen). Tastennummern 0–34 laut Tabelle dort.
  Erkennung und Event-Modus sind in t-64 bereits umgesetzt (`src/keyboard/TDeckKB.cpp`,
  `src/tdeck/logic/EventKeyboard.*`) und werden übernommen/angepasst.
- **Notbetrieb ohne T-Keyboard** (nach dem Hinweis): Es wird der Raw-Modus `0x03` versucht (LilyGO-Firmware ab
  Juni 2025; Erkennung wie in `~/t-doom/main/tdeck_doom.cpp`, `keyboard_try_raw`). Klappt er, wird aus den
  gepollten Spaltenbytes der Tastenzustand abgeleitet (gleiche Belegung). Klappt er nicht (alte Firmware, nur
  Zeichen ohne Loslassen), lassen sich Spieleliste und Menü bedienen, im Spiel wird jede Taste nur kurz (~50 ms)
  gedrückt – der Hinweis-Bildschirm sagt dann ausdrücklich, dass Spiele so nicht richtig spielbar sind.
- Build: PlatformIO mit pioarduino (Arduino-Core 3.3.x / ESP-IDF 5.x), wie t-64 (`platformio.ini` dort). Die
  IDF-5-App startet unter dem T-Boot-Bootloader (in t-64 auf Hardware bestätigt).
- T-Boot-Slots `ota_0` (0x1A0000) / `ota_1` (0x6A0000), je 5 MB – die App muss darunter bleiben.
- T-Boot-Integration über `lib/TBootApi` (Kopie aus t-64/T-Boot, MIT): `tbootReturnToLauncher()`,
  `tbootNvsNamespace()`, `tbootSleepMinutes()`, `tbootKbLightLevel()`; Erkennung „unter T-Boot“ wie
  `src/tdeck/TBootMode.h` in t-64.
- Lizenzen: nofrendo-Kern (LGPL-2 laut Dateiköpfen), DSN-Repo GPL-3.0, t-64 GPL-3.0 → t-NES unter GPL-3.0;
  Herkunft und Lizenzen in README/`licenses/` nennen. Kein Splash-Bild oder Material aus DSN übernehmen, das nicht
  zum Kern gehört.
- Keine ROMs im Repo oder in der Firmware.

## Approaches (Wege, die erwogen wurden)

| Weg | Inhalt | Abwägung |
|---|---|---|
| **A (gewählt)** | Neues PlatformIO-Projekt: nofrendo-Kern aus DSN + neue T-Deck-Plattformschicht; Tastatur, SD-Bus, T-Boot, `app_desc.py`, Schlaf/Ausschalten aus t-64 übernommen | schlank, nur T-Deck, heikle Teile stammen aus Code, der auf dem Gerät läuft; Menü/Liste/Einstellungen werden neu geschrieben (nach t-64-Muster) |
| B | t-64 forken, C64-Kern gegen nofrendo tauschen | Menü/Einstellungen sofort da, aber t-64 ist um die T-HMI-C64-Struktur gebaut (viele Boards, BLE, SDL, C64-Matrix) – mehr Abriss als Wiederverwendung |
| C | Reines ESP-IDF wie t-doom | mehr Kontrolle, aber DSN und alle t-64-Teile sind Arduino-Code; kaum etwas direkt übernehmbar |

Entscheidung des Nutzers: **A**. espressif/esp32-nesemu (ESP-IDF 3, Make, klassischer ESP32) scheidet als direkte
Basis aus, weil DSN derselbe Kern bereits für ESP32-S3/Arduino ist.

## Vom Nutzer entschieden

- Zielspiele Mario, Zelda, Tetris; gespielt wird mit der Tastatur, nicht mit dem Trackball.
- T-Keyboard-Firmware ist die Voraussetzung; bei alter/nicht kompatibler Firmware ein Hinweis beim Start.
- Standardbelegung WASD / K=B / L=A / Enter=Start / rechte Shift=Select, im Einstellungs-Bildschirm änderbar.
- Savestates einbauen.
- Savestate enthält den Batterie-Spielstand; vor dem Laden Sicherung der `.sav` als `.sav.bak`.
- Uhrzeit über T-Boot nutzen; WLAN-Einstellungen von T-Boot übernehmen.
- Repos: GitHub `steitec/t-nes` (Stil wie t-64) und NAS `TNES.git`.
- Weg A.

## Entscheidungen des Designers (vom Nutzer korrigierbar)

- Spieleordner `/nes/`; `.sav` und `.ss0`–`.ss3` neben der ROM.
- 4 Savestate-Plätze pro Spiel, keine Vorschaubilder.
- Zeit zuerst von T-Boot übernehmen, sonst kurz WLAN mit T-Boots Zugangsdaten; nie WLAN während der Emulation.
- Menü im Spiel per Trackball-Klick (kurz, da der Trackball im Spiel sonst nichts tut) oder Alt + Backspace.
- Bild 1:1 mit schwarzen Rändern.
- Einstellungs-Eintrag in der Spieleliste; Schlafzeit/Tastaturlicht dort nur ohne T-Boot (unter T-Boot gelten dessen
  Werte, wie in t-64).
- Alt + Backspace (Menü) hat Vorrang vor der Belegung; wird Alt oder Backspace einer NES-Taste zugewiesen, bleibt
  das Menü-Kürzel trotzdem aktiv.
- Notbetrieb über Raw-Modus bzw. Zeichenmodus nach dem Hinweis, statt die App zu blockieren.

## Dem Builder überlassen

- Display-Ansteuerung (Arduino-SPI wie t-64 oder `esp_lcd`/`spi_master` mit DMA), Aufteilung auf die Kerne
  (Vorschlag: Emulation Kern 1, Display + Ton Kern 0), Puffer im PSRAM vs. internem RAM.
- I2S-Treiber (neuer `i2s_std` wie in t-64 `src/sound/I2SSound.h` bevorzugt, nicht der Legacy-Treiber aus DSN)
  und Samplerate.
- Wie das Batterie-SRAM-Schreiben an nofrendo angebunden wird (nofrendo schreibt SRAM nur in `rom_free`).
- Aussehen von Spieleliste, Menü und Einstellungs-Bildschirm (Textdarstellung wie t-64 `TextRenderer`).
- Ob und wie Teile von t-64 als Kopie oder als gemeinsame Bibliothek übernommen werden (Kopie ist in Ordnung).
- Projektaufbau, Teststruktur, Reihenfolge der Meilensteine (Vorschlag: erst Bild + Tastatur mit einer ROM, dann
  Ton, dann Liste/Menü/Einstellungen, dann SRAM/Savestates, dann Schlaf/T-Boot-Feinheiten).

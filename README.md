# Stolper Recall

Ein Plugin für das 4ms MetaModule. Es speichert 32 „Presets“ für Stolperbeats und ruft sie per MIDI Program Change ab, zum Beispiel vom Arturia KeyStep Pro.

*English: a 4ms MetaModule plugin that turns one MIDI Program Change into the set of notes that selects patterns, shuffle and feeling on a Stolperbeats. Manual in German below.*

<img src="art/preview.png" width="260" alt="Panel von Stolper Recall">

> **Status 0.1.0:** Die Logik ist mit automatischen Tests geprüft und das Plugin baut für das MetaModule. Auf echter Hardware ist es noch nicht getestet.

Inoffizielles Projekt, nicht verbunden mit Making Sound Machines, 4ms oder Arturia.

## Voraussetzungen

- MetaModule mit Firmware 2.4 oder neuer
- KeyStep Pro mit Firmware 2.5 oder neuer (sendet Program Changes pro Pattern)
- Stolperbeats mit `MIDI_ENABLE_INPUT` eingeschaltet (Standard)

## Installation

1. `StolperRecall.mmplugin` in den Ordner `metamodule-plugins` auf der SD-Karte oder dem USB-Stick kopieren.
2. Am MetaModule unter **Settings > Plugins** laden.
3. Das Modul **Stolper Recall** in einen Patch einfügen.

## Verkabelung

```
KeyStep Pro  <--- USB --->  MetaModule
KeyStep Pro MIDI Out 2  --- DIN auf TRS --->  Stolperbeats MIDI In
```

Einstellungen am KeyStep Pro:

- **MIDI Out 2 auf Thru** (Utility > MIDI Settings). So gelangen die Noten vom MetaModule über USB zu Stolperbeats.
- **MIDI-Eingangskanäle der Spuren abschalten**, sonst spielen die Spuren die Noten selbst.
- **Program Change** für eine Spur einschalten und je Pattern eine Nummer vergeben.
- Netzteil anschließen.

## Ein Preset anlegen

1. Mit **SLOT** einen Speicherplatz wählen.
2. Kick, Snare usw. einstellen. Jede Änderung geht sofort an Stolperbeats, du kannst also nach Gehör arbeiten. **Off** sendet nichts und lässt die Spur unverändert.
3. **STORE** drücken. Ein vorhandenes Preset in diesem Slot wird überschrieben.
4. **Den Patch im MetaModule speichern.** Die Slots liegen im Patch; ohne Speichern sind sie nach dem Ausschalten weg.

## Abrufen

- **Program Change:** Der erste Program Change lädt Slot 1, der zweite Slot 2 und so weiter bis 32. Das Display zeigt unter „PC in“ die zuletzt empfangene Nummer, gezählt ab 1. Zählt dein Gerät ab 0, ist die Anzeige um eins höher.
- **RECALL:** lädt den gewählten Slot.
- **TRIG:** wie RECALL, per Trigger. Ist **SLOT CV** gepatcht, wählt 0–10 V dabei den Slot.

Ein leerer Slot sendet nichts und ändert nichts.

## Regler und Buchsen

| Element | Funktion |
|---|---|
| KICK bis PERC 2 | Pattern 1–24 der aktiven Bank, Kanal 1–6 |
| SHUFFLE | 7 Shuffles, Kanal 8 |
| FEELING | 16 Kombinationen aus Feeling und Timing, Kanal 9 |
| BANK CV | Spannung 0–5 V, wird im Slot mitgespeichert |
| Buchse BANK | gibt diese Spannung aus |
| LED MIDI | leuchtet beim Senden |

**Bank:** Per MIDI lässt sich die Bank nicht wechseln. Dafür die Buchse BANK mit „Shuffle + Bank CV In“ verbinden und BANK CV nach Gehör einstellen. Dieser Eingang steuert auch den Shuffle. Lass SHUFFLE dann am besten auf Off.

## Optionen (Modulmenü)

- **PC channel:** Kanal, auf den das Modul hört. Standard ist „Any“. Stelle hier den Kanal deiner Program-Change-Spur ein, wenn andere Spuren eigene Program Changes senden.
- **Ignore repeated PC:** Kommt derselbe Program Change noch einmal, wird nichts gesendet. Standard: an.
- **Pass MIDI clock:** reicht Clock, Start und Stop weiter. Nur einschalten, wenn der KeyStep Pro auf interner Clock läuft, sonst droht eine Schleife. Standard: aus.
- **Clear slot:** leert den gewählten Slot.

## Wenn etwas nicht klappt

- **„PC in“ bleibt auf `--`:** Es kommt kein Program Change an. USB-Verbindung, Program-Change-Einstellung am KeyStep Pro und **PC channel** prüfen.
- **LED leuchtet, Stolperbeats reagiert nicht:** MIDI Out 2 steht nicht auf Thru, oder `MIDI_ENABLE_INPUT` ist aus.
- **Das MetaModule wechselt den ganzen Patch:** „MIDI PC PATCH LOAD“ unter Settings > Prefs abschalten oder einen anderen Kanal verwenden.
- **Reglerwert und Pattern-Nummer passen nicht zusammen:** Die Stolperbeats-Anleitung sagt nicht, welche Note welches Pattern wählt. Das Plugin sendet für Wert 1 die Note 0. Stelle nach Gehör ein, gespeichert wird genau das, was du hörst.
- **Umschaltung kommt erst beim Start:** Der KeyStep Pro ordnet Program Changes Patterns zu, nicht Projekten. Mit RECALL kannst du vorher von Hand laden.

## Selbst bauen

Benötigt CMake, Ninja, `arm-none-eabi-gcc` 12.3 und das [MetaModule Plugin SDK](https://github.com/4ms/metamodule-plugin-sdk).

```sh
git clone --recursive https://github.com/4ms/metamodule-plugin-sdk
export METAMODULE_SDK_DIR=$PWD/metamodule-plugin-sdk
cd metamodule-stolper-recall
tests/run.sh
cmake -B build -G Ninja && cmake --build build
```

Das Ergebnis liegt in `metamodule-plugins/`.

## Lizenz

GPL-3.0-or-later, siehe [LICENSE](LICENSE).

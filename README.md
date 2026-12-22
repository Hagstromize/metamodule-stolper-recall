# Stolper Recall

Ein kleines Plugin für das 4ms MetaModule. Es wechselt die Bank an Stolperbeats per CV, gesteuert über MIDI Program Change, zum Beispiel vom Arturia KeyStep Pro.

*English: a minimal 4ms MetaModule plugin. 16 slots hold one voltage each (0–5 V). MIDI Program Change n selects slot n, so a sequencer can switch banks on a Stolperbeats through its CV input. Manual in German below.*

<img src="art/preview.png" width="130" alt="Panel von Stolper Recall">

> **Status 0.2.0:** Die Logik ist mit automatischen Tests geprüft und das Plugin baut für das MetaModule. Recall und CV-Ausgang sind auf echter Hardware noch nicht bestätigt.

Inoffizielles Projekt, nicht verbunden mit Making Sound Machines, 4ms oder Arturia.

## Voraussetzungen

- MetaModule mit Firmware 2.4 oder neuer
- KeyStep Pro mit Firmware 2.5 oder neuer (sendet Program Changes pro Pattern)

## Installation

1. `StolperRecall.mmplugin` in den Ordner `metamodule-plugins` auf der SD-Karte oder dem USB-Stick kopieren.
2. Am MetaModule unter **Settings > Plugins** laden.
3. Das Modul **Stolper Recall** in einen Patch einfügen und **BANK CV** mit einem Ausgang des MetaModule verbinden.

Umstieg von 0.1.0: altes Modul aus dem Patch löschen und neu einfügen. Die alten Slots werden nicht übernommen.

## Verkabelung

```
KeyStep Pro  --- USB --->  MetaModule  --- Patchkabel --->  Stolperbeats "Shuffle + Bank CV In"
```

Ein MIDI-Kabel zu Stolperbeats ist nicht nötig.

## Bedienung

1. **SLOT** auf 1 stellen.
2. **VOLT** drehen, bis an Stolperbeats die gewünschte Bank aktiv ist. Der Wert gehört sofort zum Slot, es gibt keine Speichertaste.
3. Mit Slot 2 und weiteren wiederholen.
4. **Den Patch im MetaModule speichern**, sonst sind die Werte nach dem Ausschalten weg.
5. Am KeyStep Pro für eine Spur Program Change einschalten und je Pattern eine Nummer vergeben.

Der erste Program Change wählt Slot 1, der zweite Slot 2 und so weiter bis 16. Höhere Nummern ändern nichts.

Das Display zeigt Slot, Spannung und unter „PC in“ die zuletzt empfangene Nummer, gezählt ab 1. Zählt dein Gerät ab 0, ist die Anzeige um eins höher.

**Tipp:** Such die Spannungen, bei denen die Bank umspringt, und stell VOLT in die Mitte dazwischen. Dann bleibt die Auswahl stabil.

**Shuffle:** Der Eingang an Stolperbeats steuert Shuffle und Bank gemeinsam. Mit der Spannung kann sich also auch der Shuffle ändern.

## Option (Modulmenü)

- **PC channel:** Kanal, auf den das Modul hört. Standard ist „Any“. Stelle hier den Kanal deiner Program-Change-Spur ein, wenn andere Spuren eigene Program Changes senden.

## Wenn etwas nicht klappt

- **„PC in“ bleibt auf `--`:** USB-Verbindung, Program-Change-Einstellung am KeyStep Pro und **PC channel** prüfen.
- **Die Zahl stimmt, die Bank wechselt nicht:** Ist BANK CV im Patch mit dem richtigen Ausgang verbunden? Es lassen sich nur Banken wählen, die an Stolperbeats aktiv sind.
- **Das MetaModule wechselt den ganzen Patch:** „MIDI PC PATCH LOAD“ unter Settings > Prefs abschalten oder einen anderen Kanal verwenden.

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

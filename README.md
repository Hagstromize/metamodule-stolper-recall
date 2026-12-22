# Stolper Recall

Ein kleines Plugin für das 4ms MetaModule. Es wechselt Bank und Shuffle an Stolperbeats per CV, gesteuert über MIDI Program Change, zum Beispiel vom Arturia KeyStep Pro.

*English: a minimal 4ms MetaModule plugin. 16 slots hold two voltages each (0–5 V). MIDI Program Change n selects slot n, so a sequencer can switch bank and shuffle on a Stolperbeats through its CV inputs. Manual in German below.*

<img src="art/preview.png" width="240" alt="Panel von Stolper Recall">

> **Status 0.3.1:** Läuft auf echter Hardware (MetaModule mit MetaAIO-Expander, KeyStep Pro, Stolperbeats).

Inoffizielles Projekt, nicht verbunden mit Making Sound Machines, 4ms oder Arturia.

## Voraussetzungen

- MetaModule mit Firmware 2.4 oder neuer
- KeyStep Pro mit Firmware 2.5 oder neuer (sendet Program Changes pro Pattern)

## Installation

1. `StolperRecall.mmplugin` aus dem [neuesten Release](https://github.com/Hagstromize/metamodule-stolper-recall/releases/latest) laden und in den Ordner `metamodule-plugins` auf der SD-Karte oder dem USB-Stick kopieren.
2. Am MetaModule unter **Settings > Plugins** laden.
3. Das Plugin auf **Preload** stellen: unter **Settings > Plugins** das geladene **StolperRecall** anklicken und Preload einschalten. Sonst fehlt es nach jedem Neustart.
4. Das Modul **Stolper Recall** in einen Patch einfügen und die Buchsen **BANK** und **SHUFFLE** mit zwei Ausgängen des MetaModule verbinden.

Umstieg von 0.2.0: Die Bank-Werte bleiben erhalten, Shuffle startet bei 0 V. Umstieg von 0.1.0: altes Modul aus dem Patch löschen und neu einfügen.

## Verkabelung

```
KeyStep Pro  --- USB --->  MetaModule  --- BANK ----->  Stolperbeats Bank CV In
                                      --- SHUFFLE -->  Stolperbeats Shuffle CV In
```

Ein MIDI-Kabel zu Stolperbeats ist nicht nötig.

## Bedienung

1. **SLOT** auf 1 stellen.
2. **BANK** drehen, bis an Stolperbeats die gewünschte Bank aktiv ist, dann **SHUFFLE** auf den passenden Shuffle. Die Werte gehören sofort zum Slot, es gibt keine Speichertaste.
3. Mit Slot 2 und weiteren wiederholen.
4. **Den Patch im MetaModule speichern**, sonst sind die Werte nach dem Ausschalten weg.
5. Am KeyStep Pro für eine Spur Program Change einschalten und je Pattern eine Nummer vergeben.

Der erste Program Change wählt Slot 1, der zweite Slot 2 und so weiter bis 16. Höhere Nummern ändern nichts.

Das Display zeigt Slot, beide Spannungen und unter „PC“ die zuletzt empfangene Nummer, gezählt ab 1. Zählt dein Gerät ab 0, ist die Anzeige um eins höher.

**Tipp:** Such die Spannungen, bei denen Bank oder Shuffle umspringt, und stell den Regler in die Mitte dazwischen. Dann bleibt die Auswahl stabil.

## Option (Modulmenü)

- **PC channel:** Kanal, auf den das Modul hört. Standard ist „Any“. Stelle hier den Kanal deiner Program-Change-Spur ein, wenn andere Spuren eigene Program Changes senden.

## Wenn etwas nicht klappt

- **„PC“ bleibt auf `--`:** USB-Verbindung, Program-Change-Einstellung am KeyStep Pro und **PC channel** prüfen.
- **Die Zahl stimmt, die Bank wechselt nicht:** Ist die Buchse BANK im Patch mit dem richtigen Ausgang verbunden? Es lassen sich nur Banken wählen, die an Stolperbeats aktiv sind.
- **Das Modul ist nach einem Neustart schwarz:** Das Plugin wurde beim Start nicht geladen. Preload einschalten (siehe Installation, Schritt 3) und die Datei auf der Karte nicht umbenennen. Steht es schon auf der Liste, hilft die Reihenfolge: Bricht ein Plugin mit einem Ladefehler ab oder ist der Speicher voll, überspringt das MetaModule alle folgenden. Also **Pre-load None**, neu starten, StolperRecall zuerst laden, dann die anderen, danach **Pre-load Current**.
- **Am MetaAIO-Expander kommt nichts an, an den normalen Ausgängen schon:** Unter Settings > Info muss „MetaAIO connected“ stehen. Dann alle Kabel aus den Expander-Ausgängen ziehen, unter Settings > System den Hardware-Test starten und den Patch neu laden.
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

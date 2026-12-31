# Genesis · Silvester 2027

Die Show startet automatisch. Raketen steigen über der Stadt auf und spiegeln sich im Wasser. Mit **F** startest du jederzeit das Finale mit symmetrischen Salven und der Jahreszahl aus goldenen Funken.

![Finale der Silvestershow](preview.jpg)

## Starten

- **Windows x64** – Im Projektordner `Start-Genesis.bat` doppelklicken. Sie entpackt das lokale [Genesis-Windows-x64.zip](https://raw.githubusercontent.com/DEXRAY/bloodDemo/main/Genesis-Windows-x64.zip). Alternativ alles entpacken und `Genesis.exe` starten. Beim Update EXE und DLL zusammen ersetzen.
- **Browser** – Die enthaltene `Genesis.html` lokal öffnen. Sie enthält beide WebAssembly-Module und braucht weder Netz noch Server.
- Das eingecheckte Windows-Paket ist ein unsignierter Cross-Build mit Blood 0.0.28 und Zig/MinGW. Die Browserfassung wurde in Chromium geprüft. Die native Windows-Darstellung ist noch unbestätigt.

## Steuerung

| Eingabe | Effekt |
|---|---|
| Linksklick oder Tippen | Rakete zum Ziel schicken |
| 1 | Chrysantheme mit goldenem Kern |
| 2 | Goldregen mit fallenden Glitzerfunken |
| 3 | Geneigter Doppelring |
| 4 | Kaskade mit verzögerten Tochterexplosionen |
| 5 | Feuerspirale mit gegenläufigen Armen in Gold und Türkis |
| F oder Rechtsklick | Finale 2027 |
| A | Automatische Starts umschalten |
| L | Wechsel zwischen Silvestershow und Particle Life |
| Leertaste / R | Pause / Neustart |
| H / F11 | Anzeigen ausblenden / Vollbild |
| Esc | Windows-Anwendung beenden |

Die Tasten 1 bis 5 starten einen Effekt in der Mitte und wählen ihn für den nächsten Klick aus. Bei normalem Tempo und 60 Schritten pro Sekunde beginnt das erste automatische Finale nach 24 Sekunden, danach alle 30 Sekunden. In der Browserfassung kannst du das Tempo verändern.

Im Modus **Particle Life** wechseln die Tasten 1 bis 4 zwischen Orbit, Zellen, Jagd und Zufall. Die linke Maustaste zieht an, die rechte stößt ab.

## Technik

- `fireworks.blood` steuert Raketen, Luftwiderstand, Schwerkraft, Funken, Choreografie und Ziffern. Ein Ringpuffer hält maximal 8192 Partikel.
- `night.h` zeichnet Lichtspuren, Sterne, Skyline und Wasser. `windows.c` bindet diesen Renderer direkt ein. `display.c` exportiert ihn für den Browser.
- `main.blood` enthält weiterhin die Particle-Life-Physik mit räumlicher Unterteilung und maximal 24 Stichproben pro Nachbarzelle. `benchmark.py` misst diesen Modus.
- `scale.h` enthält Farbabbau und bilineare Skalierung. Der Windows-Host nutzt einen Bildpuffer und stoppt den Timer in der Pause.
- `.agents/skills/blood` enthält die mitgelieferte Sprachreferenz und die MIT-Lizenz von Anomaly.

## Build

Windows mit PowerShell 7, Blood 0.0.28, Clang 16+, lld-link und Visual Studio C++ Build Tools samt Windows SDK im Developer-Terminal.

```powershell
./build.ps1
```

Der Windows-Build übernimmt die schon generierte HTML-Datei. Nach Änderungen an Simulation oder Renderer die Browser-Version mit Blood, Clang, wasm-ld, Python 3 und Node.js neu erzeugen.

```sh
blood check
blood test
blood lint
blood build --release --target wasm32 --emit cdylib -o core.wasm
clang --target=wasm32 -O3 -nostdlib -ffreestanding -Wl,--no-entry,--export=buffer,--export=draw display.c -o display.wasm
python pack.py core.wasm display.wasm
node smoke.mjs
```

Der Integrationstest prüft beide Simulationsmodi einschließlich aller fünf Raketen, des automatischen Finales und der Bildausgabe.

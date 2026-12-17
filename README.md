# Silent Hill 2 Exploration

Silent Hill 2 Exploration v2.2.2 lets you explore Silent Hill 2: Enhanced Edition on PC with a free camera, noclip, 384 destinations and one-click access to all items. Press **F4** to toggle the camera or **F8** to open the bilingual menu. The Windows installer lets you choose your game folder.

## Installation

1. Close the game and run **SH2-Exploration-Setup.exe** from the [latest release](https://github.com/LullabyGamesStudio/Silent-Hill-2-Exploration-MOD/releases/latest).
2. Click **Browse…** or **Parcourir…** and choose the folder containing `sh2pc.exe` and the Enhanced Edition `d3d8.ini`.
3. Click **Install mod**. Once installation finishes, launch the game, load a save and press **F8**.

The bottom-right corner of every menu tab shows the version loaded by the game.

The installer includes the mod and checks for the supported 32-bit PC 1.0 executable. The release also includes a ZIP for manual installation.

## In-game controls

| Control | Action |
| --- | --- |
| F8 | Open or close the menu during gameplay |
| F4 | Toggle the free camera directly |
| F6, or the language button at the top | Switch between French and English in any tab. The menu starts in French and remembers your choice. |
| Tab / Shift + Tab | Move to the next or previous tab |
| F7 | Toggle noclip with the follow camera |
| Arrow keys, Page Up / Page Down, Shift | Move, rise or descend, and speed up in noclip |

### Free camera

Press **F4** to detach the view. Press it again to return to the game camera. The same option is available under **Exploration** in the menu. Use the number row or the numeric keypad with Num Lock on.

| Keys | Camera movement |
| --- | --- |
| 8 / 2 | Forward / backward |
| 4 / 6 | Strafe left / right |
| 7 / 9 | Turn left / right |
| 1 / 3 | Look up / down |
| Page Up / Page Down | Rise / descend |
| Shift | Move faster |

Select **Disable free camera** in the same menu to restore the normal view. **F7** switches to noclip with the follow camera. Travelling to another location ends either mode.

## Screenshots

The four tabs are shown in English below. [View the same screens in French.](docs/screenshots/fr/)

### Exploration

![Exploration menu over gameplay, showing noclip, free camera and session markers](docs/screenshots/exploration.png)

Enable noclip or free camera, mark where you are, or return to that spot during the same session.

### Locations

![Locations tab with a search field, area filter and named destinations with map codes](docs/screenshots/locations.png)

Search in either language or by map code. Choose a destination from the current scenario and select **Travel to this location**.

### Inventory

![Inventory tab with Give me all items checked and 85 out of 85 item types held](docs/screenshots/inventory.png)

One click gives you weapons, ammunition, healing supplies, keys, puzzle pieces and ending items. Clearing the checkbox keeps the items. Key items can affect story progression, so use a separate save slot for exploration.

### Credits

![Credits tab with the Lullaby Games Studio logo above the development credit](docs/screenshots/credits.png)

Developed by Lullaby Games Studio with the help of ChatGPT Astra.

## Build

Run `sources\build.cmd` with the i686 LLVM-MinGW tools on your PATH. The output is `sources\Exploration.asi`. The [French guide](Lisez-moi.txt) and [English guide](Readme-en.txt) also cover manual installation.

Run `setup\build.ps1` in Windows PowerShell to build the standalone installer from the root `Exploration.asi` and installation script.

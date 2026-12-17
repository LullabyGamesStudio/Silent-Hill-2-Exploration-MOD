# Silent Hill 2 Exploration

| [⬇ Télécharger / Download · v2.1 (Windows ZIP)](https://github.com/LullabyGamesStudio/Silent-Hill-2-Exploration-MOD/raw/refs/heads/main/downloads/SH2-Exploration-v2.1.zip) | [Installation](#installation) | [Captures / Screenshots](#screenshots) |
| :---: | :---: | :---: |

Silent Hill 2 Exploration is an in-game mod for Silent Hill 2: Enhanced Edition. Fly through walls with a camera that follows you, jump to 384 locations across both scenarios, and unlock every weapon and item with one click.

## Installation

Close the game and extract the downloaded ZIP. Run `Installer.cmd` if the game is in `D:\Games\Silent.Hill.2.Director.Cut`. For a different folder, run `Installer.cmd "C:\path\to\game"` from a command prompt. The installer checks for the supported 32-bit PC 1.0 executable and the Enhanced Edition ASI loader configuration.

## In-game controls

| Control | Action |
| --- | --- |
| F8 | Open or close the menu during gameplay |
| F6, or the language button at the top | Switch between French and English in any tab. The menu starts in French and remembers your choice. |
| Tab / Shift + Tab | Move to the next or previous tab |
| F7 | Toggle noclip with the follow camera |
| Arrow keys, Page Up / Page Down, Shift | Move, rise or descend, and speed up in noclip |

## Screenshots

The four tabs are shown in English below. [View the same screens in French.](docs/screenshots/fr/)

### Exploration

![Exploration menu over gameplay, showing Enable noclip, Mark my position and Return to marker](docs/screenshots/exploration.png)

Enable noclip, mark where you are, or return to that spot during the same session.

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

# Cosmic Crumbs

A native Windows idle game. Bake your first 15 cookies by hand, buy an Auto Clicker, then reinvest earnings in five producer types and their stacking upgrades.

![The native bakery's opening screen](docs/bakery.png)

## Play

Download the Windows x64 player ZIP, extract it and open **CosmicCrumbs.exe** on Windows 10 or 11. The executable contains the artwork, font pixels, sound effects and game rules. It uses the Windows libraries already on the machine and runs offline. See [PLAY.txt](PLAY.txt) for controls and save transfers.

## How the desktop version works

The original game used JavaScript for its rules, HTML and CSS to display the bakery, and browser storage to remember progress. The desktop edition implements the same rules in C. It draws the pixel art into a memory buffer and uses Windows GDI to display the finished frame. Win32 handles input, the window and file dialogs. Compiling those parts into a Windows executable replaces the browser's role. A game engine is optional for this design.

The original browser edition is included in [reference/Cosmic-Crumbs.html](reference/Cosmic-Crumbs.html). The desktop build does not load this file.

## Build on Windows

1. Install **Build Tools for Visual Studio** or **Visual Studio Community**. In the installer, select **Desktop development with C++**, the **MSVC x64/x86 build tools**, and a **Windows 10 or 11 SDK**. The C compiler and Windows resource compiler come with those components.
2. Extract this source archive into a writable folder. Open Command Prompt or PowerShell in the folder containing this README and run the following command.

   ```powershell
   .\build.cmd
   ```

3. The script locates the x64 compiler, compiles and runs the economy and save tests, embeds the icon and manifest, builds the game and prepares the player ZIP. It uses Windows PowerShell for ZIP creation. If the compiler cannot be found, open **x64 Native Tools Command Prompt for VS** in the same folder and run the script again.
4. Launch **build/CosmicCrumbs.exe**. To distribute your build, use **build/Cosmic-Crumbs-1.0.0-Windows-x64.zip**.

The source includes the generated artwork and audio data, so the normal build only needs the Windows tools above. Microsoft documents the compiler setup in its [command-line build walkthrough](https://learn.microsoft.com/en-us/cpp/build/walkthrough-compiling-a-native-cpp-program-on-the-command-line).

## Bring your browser save

In the HTML edition, choose **Save game → Export save**. In the desktop version choose **Save game → Import save**, select the JSON file and confirm. Export the desktop save first if you want to keep the current bakery as well. Transfers work in either direction. Continuing in one edition updates that edition's save.

Desktop autosaves live at `%LOCALAPPDATA%\CosmicCrumbs\save.json`. The game writes a temporary file and replaces the previous save once the new file is complete. Imports validate the whole record before changing the bakery. If an existing save is unreadable, the game preserves it and offers manual export. For isolated playtesting, set `COSMIC_CRUMBS_SAVEDIR` to a writable folder with an existing parent directory before launching.

## Edit the game

| File | What to change |
| --- | --- |
| `src/game.c` | Producer names, base prices, production rates, milestones and multipliers |
| `src/save.c` | The version 1 JSON reader and writer shared in format with the browser edition |
| `src/screen.c` | Layout, hit targets, pixel rendering and display labels |
| `src/windows.c` | Windows input, sound, autosave, import and export |
| `assets/` | Original sprites, pixel font and executable icon |
| `tests/game_tests.c` | Regression checks for purchases, unlocks, save round trips and offline time |

For example, the first entry in `shop` in `src/game.c` sets the Auto Clicker price to 15 and its production to 1 cookie per second. Change the price, update the first-purchase test and the player instructions, then rebuild. If you add a producer, also extend the save format and migrate existing saves.

To edit artwork, change the source assets, regenerate `src/art.inc` and the icon with the following commands, then run the normal build. Python, Pillow and fontTools are only used for this optional asset-generation step.

```powershell
py -m pip install Pillow fonttools
py tools/pack_art.py
.\build.cmd
```

## Test a release

The included release was cross-compiled for Windows x64. Its executable headers, GUI subsystem, imports, icon, manifest and embedded resources were checked. Its native opening and upgrade screens were rendered and inspected. Across 120 browser-save fixtures and 4,800 actions, the native economy matched the browser game. The original browser reader accepted all 120 native exports. Live testing on Windows remains pending.

After a Windows build, close any running Cosmic Crumbs window and run the GUI test below in PowerShell. It launches the game in a temporary save folder, bakes 15 cookies, buys a producer, closes the game, reopens it and checks the restored state.

```powershell
.\tests\windows-smoke.ps1
```

To test the downloaded player executable itself, supply its extracted path.

```powershell
.\tests\windows-smoke.ps1 -Exe "C:\Games\CosmicCrumbs.exe"
```

The included GitHub Actions workflow builds and runs those checks on a Windows runner when you push the source or start the workflow manually. Its artifact contains the player ZIP. For a public release, also try an import/export round trip using the file pickers on a Windows PC.

## Share the game

**With a friend.** Send the player ZIP. They extract it and run the EXE. Personal saves stay in the Windows user's application-data folder.

**On GitHub.** Put this source folder's contents at the root of your game repository, including `.github/workflows`. Once its Windows build passes, open **Releases → Draft a new release**, create a tag such as `v1.0.0`, attach the player ZIP and publish. The ZIP is the download for players. GitHub also provides the tagged source. [GitHub release instructions](https://docs.github.com/en/repositories/releasing-projects-on-github/managing-releases-in-a-repository)

**On itch.io.** Create a game project, choose **Downloadable**, upload the player ZIP and mark the upload for **Windows**. Add your description and a screenshot, save the draft, then set the page visibility to **Public** when you want people to download it. The image in `docs/bakery.png` shows the native opening screen. [itch.io project guide](https://itch.io/docs/creators/getting-started)

The supplied executable is unsigned. Windows SmartScreen can show a reputation warning for an unfamiliar download. Microsoft explains code signing and download reputation in its [SmartScreen guidance](https://learn.microsoft.com/windows/apps/package-and-deploy/smartscreen-reputation).

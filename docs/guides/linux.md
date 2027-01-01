---
title: Linux and Steam Deck
---

# Linux and Steam Deck

The Framework is made for the Windows version of the game. On Linux, Steam runs that version with Proton. The native Linux version of the game cannot load the Framework or its mods.

## Set up Steam

1. Right-click MMORPG Tycoon 2 in your library and open **Properties...**.
2. Under **Compatibility**, tick **Force the use of a specific Steam Play compatibility tool** and choose a Proton version. Steam then downloads the Windows version of the game.
3. Under **General**, enter this in **Launch Options**:

```text
WINEDLLOVERRIDES="wsock32=n,b" %command%
```

Without this line, Proton uses its own `WSOCK32.dll` and ignores the one of the Framework. The game then starts without mods and without a message.

## Install the Framework

Needs Framework Runtime 0.11.2 or later.

1. Close the game. Download `MT2Framework-<version>-windows-x64.zip` from [Nexus](https://www.nexusmods.com/mmorpgtycoon2/mods/25) or [GitHub Releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases), not the SDK ZIP.
2. Open the game folder: right-click the game, then **Manage** and **Browse local files**. `MT2.exe` must be there. If it is missing, step 2 above is not done yet.
3. Copy `WSOCK32.dll`, `MT2Framework.dll` and the `mt2fw` folder from the ZIP beside `MT2.exe`.
4. Create the text file `mt2fw.json` beside `MT2.exe`:

```json
{"enabled": true, "profile": "mt2fw-profile"}
```

5. Extract each mod so that its `mod.json` is at `mt2fw-profile/mods/<mod-id>/mod.json` in the game folder.
6. Start the game through Steam and press **F10**.

The Framework keeps its own saves in `mt2fw-profile/game-data`. Your existing worlds stay where they are and are not shown in the modded game.

## Nothing happens

Look for `mt2fw-profile/bootstrap.jsonl` in the game folder.

- **The file is missing:** The Framework was not loaded. Check the launch option, the Proton setting and that `mt2fw.json` is beside `MT2.exe`.
- **The file is there:** Its last lines name the problem. Send it to [support.doodesch.de/modframework](https://support.doodesch.de/modframework) together with your Proton version.

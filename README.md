# MT2 Mod Framework

> 🛟 **Need help or found a bug?** Get support at [support.doodesch.de/modframework](https://support.doodesch.de/modframework).

[![Discord](https://mods.doodesch.de/img/badge.svg)](https://mods.doodesch.de)

![MT2 Mod Framework - Install once. Play community mods.](assets/nexus/banner.jpg)

The mod loader and modding interface for **MMORPG Tycoon 2**. What BepInEx and MelonLoader are for Unity games and UE4SS is for Unreal games, this is for MMORPG Tycoon 2: it loads mods and gives them functions to read and change the game.

**[I want to play with mods](#install)** | **[I want to make a mod](#make-your-own-mod)**

Runtime **0.11.2** is for game build **26719430**. Multiplayer needs Runtime **0.6.7** or later.

## Install

Needs MMORPG Tycoon 2 game build 26719430 on Steam (Windows x64), Vortex 2.8.2 or later and MT2 Mod Framework Runtime 0.11.2.

1. Install the **MMORPG Tycoon 2 Vortex Extension** (https://www.nexusmods.com/site/mods/2465) and restart Vortex.
2. Install the **Framework Runtime** `MT2Framework-<version>-windows-x64.zip` from https://www.nexusmods.com/mmorpgtycoon2/mods/25 (not the SDK ZIP).
3. Install the mod (for Multiplayer: the Multiplayer ZIP from https://www.nexusmods.com/mmorpgtycoon2/mods/28), enable it and deploy.
4. Start the game through Steam.

If mods show 'Symbolic links are not allowed', move the Vortex Mod Staging Folder to the game's drive and set Deployment Method to Hardlink Deployment. [Vortex Extension guide](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex#symbolic-links-are-not-allowed)

In the game, press **F10** or open **Mods...** in the menu. There you change the settings of your mods, open their windows and see errors.

![The Mods window with a selected mod](docs/public/media/mods-menu.png)

Without Vortex, follow the [manual installation](packaging/runtime/README.md). On Linux or Steam Deck, follow the [Linux guide](docs/guides/linux.md).

## Make your own mod

You need a text editor and the **MT2Framework-SDK** from [GitHub Releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases). A mod is a folder with a `mod.json` and a Lua file. This line is enough for a mod that gives every inn 5000 residents instead of 1000:

```lua
mt2.data.set("buildings/definitions/Inn.def", "mmoBuildingDefinition/maxResidents", 5000)
```

And this one adds a shortcut that speeds up the game:

```lua
mt2.input.bind("fast", "F9", function()
    mt2.time.set(false, 3)
end)
```

**[Create your first mod](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/quickstart.html)**: a window in the game, changed and reloaded while the game runs.

| I want to | Read |
| --- | --- |
| Know what is possible | [What you can mod](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/what-you-can-mod.html) |
| Change prices, limits, texts and icons | [Change game values](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/change-game-values.html) |
| Understand events, handles and co-op | [How mods work](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/how-mods-work.html) |
| Copy a working mod | [Cookbook](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/cookbook.html), [`examples`](examples) |
| Add a 3D model | [Import a GLB file](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/scenery.html) |
| Look up a function | [API reference](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/reference/index.html) |
| Write C++ | [C++ plugins](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/experimental/index.html) |
| Find out why it does not work | [Troubleshooting](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/guides/troubleshooting.html) |
| Let an AI agent write it | [For AI agents](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/agents/start.html) |

The SDK contains the helper with a window, the command line tool, templates, types for your editor and these docs for offline use.

<!-- roadmap:start -->
## What works today

State of [Framework 0.11.2](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases/tag/v0.11.2). Experimental parts can change with a later version. Lua mods change the running world in singleplayer only.

<picture>
  <source media="(max-width: 600px)" srcset="https://raw.githubusercontent.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/main/assets/brand/coverage-mobile.svg">
  <img src="assets/brand/coverage.svg" alt="Feature coverage: 9 available, 1 partial, 7 experimental, 1 planned, across 18 tracked areas" width="1200">
</picture>

<picture>
  <source media="(max-width: 600px)" srcset="https://raw.githubusercontent.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/main/assets/brand/roadmap-mobile.svg">
  <img src="assets/brand/roadmap.svg" alt="Roadmap: Available now - Start creating. Next priorities - Connect more mods. Longer term - More ways to create" width="1200">
</picture>

[Feature details and roadmap](docs/ROADMAP.md)
<!-- roadmap:end -->

## For contributors

Everything needed to build is in this repository. You need Visual Studio 2022 with C++, CMake, Python and Node:

```powershell
python tools/build.py --check
npm ci --ignore-scripts
npm run docs:build
```

[CONTRIBUTING.md](CONTRIBUTING.md) explains the checks and which files are generated.

## Community

[![DooDesch Mods on Discord](https://mods.doodesch.de/img/card.svg)](https://mods.doodesch.de)

Join the DooDesch Mods Discord: update pings, polls on what comes next, and playtests of new mods.

## License

Original framework code, SDK, templates, documentation and branding are [MIT licensed](LICENSE). Modders choose the license for their own original work and retain notices for redistributed template code. Dependencies keep their [original licenses](THIRD_PARTY_NOTICES.md). Game imagery and names retain their respective rights; no game binaries or original archives are included. This is an independent community project, not an official VectorStorm product. The separate multiplayer project keeps its existing license.

# MT2 Mod Framework

> 🛟 **Need help or found a bug?** Get support at [support.doodesch.de/modframework](https://support.doodesch.de/modframework).

[![Discord](https://mods.doodesch.de/img/badge.svg)](https://mods.doodesch.de)

![MT2 Mod Framework - Make room for your ideas](assets/brand/readme-banner.svg)

Runs community mods such as Multiplayer and Card Vault in **MMORPG Tycoon 2**. **[Install the Runtime](#install)**

Runtime **0.7.0** is for game build **26719430**. Multiplayer **0.1.0-beta.38** needs Runtime **0.6.7** or later.

[Install](#install) | [Make your own mod](#make-your-own-mod) | [Feature coverage](#what-can-i-build-today) | [Build and contribute](#for-contributors)

## Install

Needs MMORPG Tycoon 2 game build 26719430 on Steam (Windows x64), Vortex 2.8.2 or later and MT2 Mod Framework Runtime 0.7.0.

1. Install the **MMORPG Tycoon 2 Vortex Extension** (https://www.nexusmods.com/site/mods/2465) and restart Vortex.
2. Install the **Framework Runtime** `MT2Framework-<version>-windows-x64.zip` from https://www.nexusmods.com/mmorpgtycoon2/mods/25 (not the SDK ZIP).
3. Install the mod (for Multiplayer: the Multiplayer ZIP from https://www.nexusmods.com/mmorpgtycoon2/mods/28), enable it and deploy.
4. Start the game through Steam.

If mods show 'Symbolic links are not allowed', move the Vortex Mod Staging Folder to the game's drive and set Deployment Method to Hardlink Deployment. [Vortex Extension guide](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex#symbolic-links-are-not-allowed)

Open **Mods...** from the game menu, **Mods** on the title-screen desktop, or press **F10**. There you change settings, check dependencies and errors, reload a Lua mod or open a mod's window.

![The native Mods app with mod selection and reload controls](docs/public/media/mods-menu.png)

Prefer to install by hand? Follow the [runtime installation guide](packaging/runtime/README.md). In co-op, a mod shares its changes between players only if it brings its own multiplayer support.

## Make your own mod

Build mods with Lua and a text editor, extend them with C++, or bring your own static 3D models (GLB) into the game as scenery.

Download the separate **MT2Framework-SDK** from [GitHub Releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases). It includes the matching Runtime, portable helper, CLI, GLB importer, templates, editor types and offline documentation. Start with **Hello MT2** and the [first mod guide](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/quickstart.html). Lua needs no compiler or Python installation.

Framework 0.7.0 provides Lua API **1.4.0** with **297 functions**. Mods can change the game's own data: prices, limits, texts, icons and models. They can also run timers and tasks, call other mods and add console commands. The gameplay operations for characters, Dungeons, quests and terrain are experimental, and their world-changing actions currently run in singleplayer. Start with the [gameplay guide](docs/experimental/gameplay.md), the [Gameplay API Explorer](examples/gameplay) and the [query recipes](docs/recipes/world-queries.md).

Give your mod a central Mods entry, native game windows, searchable lists and world dashboards. Use the [complete Lua app examples](docs/recipes/lua-apps.md), or the same [native windows and previews](docs/experimental/native-document-ui.md) from C++. The UI protocol remains experimental.

[Explore the API](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/reference/index.html) | [Use an AI agent](https://doodesch-mods.github.io/MMORPGTycoon2-ModFramework/agents/start.html) | [Roadmap](docs/ROADMAP.md)

<!-- roadmap:start -->
## What can I build today?

Included in [Framework 0.7.0](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases/tag/v0.7.0). New gameplay tools are experimental. World-changing Lua gameplay operations currently run in singleplayer.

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

The [gameplay guide](docs/experimental/gameplay.md) covers action results and lifetime rules; the [machine contract](api/experimental/gameplay.json) describes each operation and its result type.

All required native source dependencies are inside this repository. Build with Visual Studio 2022 C++, CMake and Python:

```powershell
python tools/build.py --check
npm ci --ignore-scripts
npm run docs:build
```

Generated API reference, editor definitions and machine contracts share [one versioned source](api/contract.json). [CONTRIBUTING.md](CONTRIBUTING.md) explains the checks and generated-file boundaries.

## Community

[![DooDesch Mods on Discord](https://mods.doodesch.de/img/card.svg)](https://mods.doodesch.de)

Join the DooDesch Mods Discord: update pings, polls on what comes next, and playtests of new mods.

## License

Original framework code, SDK, templates, documentation and branding are [MIT licensed](LICENSE). Modders choose the license for their own original work and retain notices for redistributed template code. Dependencies keep their [original licenses](THIRD_PARTY_NOTICES.md). Game imagery and names retain their respective rights; no game binaries or original archives are included. This is an independent community project, not an official VectorStorm product. The separate multiplayer project keeps its existing license.

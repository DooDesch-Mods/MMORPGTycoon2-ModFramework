---
title: Install with Vortex
---

# Install with Vortex

The [MMORPG Tycoon 2 Vortex Extension](https://www.nexusmods.com/site/mods/2465) installs the Framework, its mods and classic mods that only replace files. The full guide is in the [Vortex Extension README](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex#vortex-guide): where files go, classic mods, moving the game folder, updating the extension and removal.

## Install

Needs MMORPG Tycoon 2 game build 26719430 on Steam (Windows x64), Vortex 2.8.2 or later and MT2 Mod Framework Runtime 0.11.0.

1. Install the **MMORPG Tycoon 2 Vortex Extension** (https://www.nexusmods.com/site/mods/2465) and restart Vortex.
2. Install the **Framework Runtime** `MT2Framework-<version>-windows-x64.zip` from https://www.nexusmods.com/mmorpgtycoon2/mods/25 (not the SDK ZIP).
3. Install the mod (for Multiplayer: the Multiplayer ZIP from https://www.nexusmods.com/mmorpgtycoon2/mods/28), enable it and deploy.
4. Start the game through Steam.

If mods show 'Symbolic links are not allowed', move the Vortex Mod Staging Folder to the game's drive and set Deployment Method to Hardlink Deployment. [Vortex Extension guide](https://github.com/DooDesch-Mods/MMORPGTycoon2-Vortex#symbolic-links-are-not-allowed)

**F10** opens Mods in the game. The SDK is a separate GitHub download and stays outside the game folder.

## For mod authors

While you work on a mod, keep its folder directly in `mt2fw-profile/mods` in the game folder. To test it like a player, pack it with `mt2fw pack` and install the ZIP in Vortex.

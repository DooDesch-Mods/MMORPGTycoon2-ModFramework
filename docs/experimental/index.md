---
title: C++ plugins and internals
---

# C++ plugins and internals

Write a C++ plugin when Lua is not enough, for example for network access, heavy calculations or access to game code. For everything else, Lua is easier: it reloads while the game runs, and an error cannot crash the game.

## Start a plugin

1. Create the project:

   ```powershell
   mt2fw new yourname.plugin C:/Mods/yourname.plugin --template native
   ```

2. Build the DLL with Visual Studio 2022 and CMake.
3. Put the mod folder into the `mods` folder of your profile and restart the game.

A plugin exports three functions and gets a host interface that offers the same operations as Lua, as JSON. The complete header is on the page [Native C++ API](../reference/native.md). It is stable: a plugin for ABI 1 keeps working with later Framework versions.

## More interfaces for plugins

These are experimental. Each has its own version, and a plugin must check it.

| Interface | Use it for |
| --- | --- |
| [Windows and documents](native-document-ui.md) | Windows in the style of the game, lists and images |
| [Desktop icon and New Game window](native-app-integration.md) | An icon on the game desktop, opening the New Game window |
| [Patches](patches.md) | Code before or after a supported game function |
| [Native services](native-services.md) | Hooks on named game functions, callbacks around each update, profiling |

## Check the Runtime version

If your plugin needs a fix from a certain Framework version, read the version resource (`VERSIONINFO`) of the loaded `MT2Framework.dll`. FileVersion and ProductVersion are the Framework version, with `0` as the fourth part. Read it from the loaded module, not from a file or a manifest. Versions before 0.5.4 do not have this resource.

## Interfaces of the Multiplayer mod

These pages describe how the Framework and the [Multiplayer mod](https://github.com/DooDesch-Mods/MMORPGTycoon2-Multiplayer) work together. You do not need them for your own mod.

- [Native routes](native-routes.md) and [ownership](native-ownership.md)
- [Steps](steps.md), [step recovery](step-recovery.md) and [step membership](step-membership.md)
- [Trace](trace.md)

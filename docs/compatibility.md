---
title: Compatibility
---

# Compatibility

Framework Runtime **0.11.2** is for MMORPG Tycoon 2 game build **26719430** on Steam (Windows x64). Multiplayer needs Runtime **0.6.7** or later.

| Part | Version |
| --- | --- |
| Lua API | 1.7.0, since Framework 0.11.0 |
| Native C++ ABI | 1 |
| Lua | 5.4 |

## Linux and Steam Deck

The native Linux version of the game cannot load the Framework. Use the Windows version with Proton and one Steam launch option, see [Linux and Steam Deck](guides/linux.md).

## After a game update

The Framework still starts on another game build and writes a warning to the log. Before it uses a game function, it compares the code with the supported build. Functions that changed stay off and report the cause. The others keep working.

## Which version does my mod need?

Set `api_version` in `mod.json` to the oldest Lua API that has every function you call. Older Framework versions then refuse the mod with a clear message instead of failing later. Each page of the [API reference](reference/index.md) names the version a function came with.

- **Stable** functions keep working in all 1.x versions of the Lua API.
- **Experimental** functions can change with any Framework version.
- [API changes](reference/changes.md) lists what each version added.

C++ plugins that need a certain Framework version can [read it from the loaded DLL](experimental/index.md#check-the-runtime-version).

## Saves

A save remembers which content packs it needs. If one is missing, the Framework names it before loading and leaves the save unchanged. Keep a content pack installed as long as a world uses its models.

## Co-op

Multiplayer is an Early Beta. Every player needs the same Multiplayer and Runtime version. The [feature overview](https://github.com/DooDesch-Mods/MMORPGTycoon2-Multiplayer#what-works-in-co-op) shows what works. Other mods run in co-op if they are made for it, see [Co-op](guides/how-mods-work.md#co-op).

## What the Framework writes into the game log

At the start it writes its own version and the ID, version and type of every mod. This helps to tell mod problems from game problems in crash reports.

## Problem reports

After a crash, the game asks at the next start whether it may send a crash report to VectorStorm. The Framework adds its own report to that window. You can read it there. **Upload** sends both reports, **Don't Upload** sends none.

When a mod stops because of an error, or reports that a session broke off, the Framework asks itself at the next start. It asks about the same problem once.

The report of the Framework has the versions of the Framework, the game and your mods, the reason, the places in the program where it crashed and the last lines of the logs. It has no save. Folder names, account numbers and addresses are removed. It goes to support.doodesch.de, the server of the Framework's developer, and is deleted after 30 days. Without your consent, nothing is sent.

<details><summary>Checksum of the supported MT2.exe</summary>

```text
7efd8ee7b97f78362e7a2f8116b327fa6b756bdce23114b68143c4c9d2dd50eb
```

</details>

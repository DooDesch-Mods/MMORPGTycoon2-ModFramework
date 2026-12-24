---
title: Compatibility
---

# Compatibility

Framework Runtime **0.8.1** is for MMORPG Tycoon 2 game build **26719430** on Steam (Windows x64). Multiplayer **0.1.0-beta.39** needs Runtime **0.6.7** or later.

| Part | Version |
| --- | --- |
| Lua API | 1.5.0, since Framework 0.8.0 |
| Native C++ ABI | 1 |
| Lua | 5.4 |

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

At the start it writes its own version and the ID, version and type of every mod. This helps to tell mod problems from game problems in crash reports. It uploads nothing.

<details><summary>Checksum of the supported MT2.exe</summary>

```text
7efd8ee7b97f78362e7a2f8116b327fa6b756bdce23114b68143c4c9d2dd50eb
```

</details>

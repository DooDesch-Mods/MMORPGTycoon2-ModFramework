---
title: Compatibility and status
---

# Compatibility and status

Framework Runtime **0.7.0** is for MMORPG Tycoon 2 game build **26719430** on Steam (Windows x64). Multiplayer **0.1.0-beta.38** needs Runtime **0.6.7** or later. Multiplayer **0.1.0-beta.37** runs with Runtime **0.6.5** or later.

Framework **0.7.0** provides Lua API **1.4.0** and native ABI **1**. Framework **0.4.0** to **0.6.7** provide Lua API **1.3.0**. The adapter targets this MT2 executable (Steam build 26719430):

```text
7efd8ee7b97f78362e7a2f8116b327fa6b756bdce23114b68143c4c9d2dd50eb
```

On another executable, the Framework logs a warning and still loads. Each hook and gameplay operation checks the exact game code it uses before it runs. A feature whose code changed stays disabled and reports the cause. The installer preserves unknown loaders and original game archives.

The Multiplayer step and determinism routes run on build 26719430 since Framework 0.6.2. In Framework 0.6.1 they were not ported yet and stayed disabled.

The runtime does not resolve internal game functions through the executable's symbol table. The adapter uses addresses and byte checks for the target build. Symbols have helped with reverse engineering, so removing them makes future adapter work harder. `tools/port_game_build.py` moves addresses and checks to a new build and reports the functions that need review.

## Runtime versions for native mods

From Framework 0.5.4, the loaded `MT2Framework.dll` includes standard Windows
`VERSIONINFO`. Both fixed FileVersion and ProductVersion are the Framework
version with a fourth part `0`, for example `0.5.4.0`; their display strings omit it
(`0.5.4`). The resource type is `VFT_DLL`, and
`OriginalFilename` is `MT2Framework.dll`. String values use table `040904b0`
with English/Unicode translation `0409`/`1200`.

For a native mod that needs a specific Runtime fix, read this resource from the
actually loaded Framework module and compare the numeric version. Do not infer
the loaded version from a package manifest or another DLL on disk. A missing or
unreadable resource does not satisfy a Runtime minimum. Releases before 0.5.4
do not provide this resource.

The Runtime version, Lua API version, native ABI version and exact experimental
draft versions are separate requirements. This resource adds no Host fields or
new Lua functions.

## Accepted behavior

Retained private-game checks cover independent Lua/native plugins, shared hooks, transactional Lua replacement, callback failure isolation, camera/time controls, native place/move/remove operations, stale handles, two authored GLB packs, persistent building identity and missing-content load rejection. Portable installation, update, ZIP import and removal were checked on a separate game copy, including Unicode profile/world names.

The empty-core p95 measured 0.3478 ms over 2048 samples in the retained paused fixture. The baseline includes the measurement probe and diagnostics, so this is not a pure uninstrumented-game benchmark. Candidate hashes remain in the acceptance record. New source/build checks do not retroactively change those historical hashes.

## Current limits

- Lua is primary. C# integration is not part of this candidate.
- GLB conversion is static scenery; animation and skeletons are unsupported.
- Selected objects expose verified public handle/position information, not arbitrary native properties.
- Root-world building references can persist; unsupported targets are rejected.
- Native plugins are not unloaded during a session. Native memory faults can terminate the game.
- Multiplayer is an Early Beta and needs Framework 0.6.7 or later on game build 26719430. Every player needs the same Multiplayer and Runtime version. Check the [Multiplayer feature overview](https://github.com/DooDesch-Mods/MMORPGTycoon2-Multiplayer#what-works-in-co-op) for the supported co-op scenarios. General Lua gameplay writes remain singleplayer-only.

## Experimental patches in 0.2.0

The [patch API](experimental/patches.md) shares ordering between Lua and native plugins. It observes the existing native Update and object-create envelopes. `api.time.set` mediates Framework requests only; it does not intercept native game clock controls.

An isolated game run confirmed real Update pairs, a shared Lua/native create observation with a confirmed placed object, a Framework speed request limited from 4 to 2, rejected and successful Lua replacement, owner-only callback failure and world-epoch change. Session-provider roles and retirement boundaries also have controlled native fixture coverage; this does not establish two-account multiplayer compatibility.

`mt2.time.set` now requires acknowledged standalone or trusted Host authority. An active supported Multiplayer plugin without a session provider has unknown authority and cannot use this operation. Clients are denied. The general multiplayer bridge fence still applies, including for a provider reporting Host.

## Reload and migration

Lua script reload stages a replacement and commits registrations at frame end. Failed replacements keep the old instance. Already executed world actions remain. Content and native plugin updates require restart.

Stable API changes stay compatible within the documented API major version. Check [generated changes](reference/changes.md), the versioned contract and migration notes before updating. A function signature check cannot establish unchanged behavior by itself.

## Modded-session identification

From 0.2.3, the Framework identifies itself and its version in the original game log before loading mods. Each loading mod is listed by ID, version and type, followed by its activation status. These startup messages help identify external code in bug and crash reports. They do not upload data or log player input, save contents or account identifiers. The exact supported game-build check remains in place.

## Multiplayer Early Beta 29

Multiplayer Early Beta 29 requires Framework Runtime **0.5.6** for character-card previews and shared class renaming. Both players need the matching Multiplayer and Runtime versions. The native preview selector is experimental Service V2; stable plugin ABI 1, Lua API 1.3.0 and its 254 functions stay unchanged. See the [native service contract](experimental/native-services.md) for exact ownership and failure behavior.

## Ability editor routes in 0.5.7

Framework 0.5.7 adds three named native presentation and editor-lifetime routes required by compatible Multiplayer ability-editor builds. The editor-lifetime route lets the Multiplayer owner protect the live Ability identity while the original game destroys its temporary editor proposal. Framework 0.5.6 does not admit these entries. Native SDK headers, stable ABI 1, Lua API 1.3.0 and all 254 functions remain unchanged. Route admission does not establish support for every ability-editing operation; check the matching Multiplayer release for its accepted actions.

## Ordered task polling in 0.5.7

During an admitted Multiplayer world update, the Framework shortens one original
task-completion polling delay from 100 ms to 10 ms. Selection requires the bound
game thread, the current entered-step receipt, an active original task-drain
scope, the exact native caller and the original 100 ms argument. The original
drain still checks its queues and locks, runs completion callbacks and logs its
waits. Other callers, threads and delays, including zero-duration yields, keep
their original arguments.

The Framework owns a named shared route at the verified EXE import thunk; it
does not replace the SDL DLL export or rewrite the import table. Existing SDK
headers and the 297-entry Multiplayer catalog are unchanged. Diagnostics add
`step.*` wall-time scopes through the existing native trace service and expose
selected/forwarded polling counters in `step_polling_delay`. These counters are
process-lifetime totals, separate from capture-epoch scope counts. Requested
milliseconds are not measured wait time or CPU usage.

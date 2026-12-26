---
title: mod.json
---

# mod.json

Every mod has a `mod.json` in its main folder.

```json
{
  "id": "yourname.hello",
  "name": "My first mod",
  "version": "1.0.0",
  "api_version": "1.0.0",
  "type": "lua",
  "entry": "main.lua",
  "capabilities": ["ui"],
  "multiplayer": "local"
}
```

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | Yes | Unique name in lowercase with a dot, for example `yourname.hello`. The mod folder has the same name. |
| `name` | Yes | The name players see. |
| `version` | Yes | Version of your mod, such as `1.2.0`. |
| `api_version` | Yes | Oldest Lua API that has every function you call, `1.0.0` to `1.4.0`. |
| `type` | Yes | `lua`, `native` for a C++ DLL, or `content` for models without code. |
| `entry` | Yes | The file to start: `main.lua`, your DLL or `content.json`. |
| `capabilities` | Yes | What the mod uses, see [Capabilities](capabilities.md). Can be empty. |
| `multiplayer` | No | `singleplayer` (default), `local` or `shared`, see [Co-op](../guides/how-mods-work.md#co-op). |
| `description` | No | One or two sentences for players, shown in the Mods window. |
| `icon` | No | Picture for the Mods window: a square PNG in the `assets` folder of your mod, 64 to 256 pixels, or the name of an icon of the game such as `icon-path`. Without it, `assets/icon.png` is used. |
| `dependencies` | No | Mods that must be installed too. |

Changes in `mod.json` need a restart of the game.

## Dependencies

```json
"dependencies": {
  "someone.library": "^1.2.0"
}
```

`1.2.0` means exactly this version, `>=1.2.0` this or a newer one, and `^1.2.0` a newer one with the same first number. If a dependency is missing or switched off, your mod does not start and the Mods window names it.

## content.json

A mod with 3D models has a `content.json` with a list of definitions. The [importer](../guides/scenery.md) creates it. Each definition has an `id` that starts with your mod ID and a colon, a `variant`, a `model` and a `material`. All paths stay inside the mod folder.

## Check it

`mt2fw check <folder>` tests everything on this page. For editors there are JSON schemas: [mod.schema.json](../public/api/1.7.0/mod.schema.json) and [content.schema.json](../public/api/1.7.0/content.schema.json).

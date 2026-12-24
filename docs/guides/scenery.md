---
title: Add a 3D model
---

# Add a 3D model

Turn a GLB file into scenery that players can place. You need no code.

![Two imported models in the game](../public/media/scenery.png)

## Import

1. Open `mt2fw/MT2FW-Helper.exe` from the SDK and choose **Import GLB**.
2. Check the preview: size, orientation and the point where the model touches the ground. Change the scale if needed.
3. Export the package into the `mods` folder of your profile.
4. Restart the game. The model is in the scenery catalog.

To see a finished package first, create one with the **Scenery Pack** template.

## What works

| Works | Does not work |
| --- | --- |
| Meshes made of triangles | Animations, skeletons, morph targets |
| Colors, vertex colors, PNG and JPEG textures inside the file | Compressed meshes, special material extensions |
| Several materials | Metallic and roughness. The game shows plain colors and textures. |

The importer names everything it cannot use.

## Place it from Lua

The importer gives every model an ID such as `yourname.scenery:pyramid`. A mod can place it with [`actions.place`](../reference/functions/actions-place.md):

```lua
mt2.actions.place("yourname.scenery:pyramid", x, y, z)
```

To bundle models with a Lua mod, register them with [`content.register`](../reference/functions/content-register.md). `examples/content` is a complete mod.

## Saves need the package

A world that uses your model needs the package to load. If it is missing, the Framework names it and leaves the save unchanged. Do not change the ID of a model you have published.

![An imported building after restarting the game](../public/media/restored.png)

The files in the package are described under [mod.json](../reference/manifests.md#content-json).

## Co-op needs the same objects

The objects of a scenery mod stay in the catalog of the game for the whole
session, also when the mod itself does not run in co-op. Players can only join
each other when they have the same objects. This also applies to a mod with
`"multiplayer": "singleplayer"`. Everyone else has to install the mod, or you
disable it and restart the game.

The name and the material of an object can differ. The check needs Framework 0.8.0
or later and a Multiplayer version that compares game data.

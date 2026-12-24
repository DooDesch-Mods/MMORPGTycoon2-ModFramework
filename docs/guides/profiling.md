---
title: Check what your mod costs
---

# Check what your mod costs

[MT2 Profiler](https://github.com/DooDesch-Mods/MMORPGTycoon2-Profiler) is a mod that shows what every mod costs per frame while you play. You do not have to change your code, because the Framework measures every call into a mod.

1. Install MT2 Profiler and restart the game.
2. Load a world, open **Mods**, select **MT2 Profiler** and choose **Open**.
3. Click your mod. The list shows each of your callbacks with file and line, and each API call.
4. For a longer test choose **Start recording**, close the window and play. Then choose **Stop recording** and **Save report**.

Reports are in `data/doodesch.profiler/reports` of the Framework profile.

## Read the result

At 60 FPS a frame has 16.7 ms for the game and all mods together. Below 0.5 ms per frame a mod is fine. From 2 ms it is heavy. A single frame above about 8 ms can be a visible stutter.

## If your mod is slow

- Do less in `update`, because it runs every frame. `mt2.timer.every(1, ...)` is enough for most displays.
- Keep the result of lists such as `objects.list`, `actors.list` or `scenery.list` instead of asking again in the same frame.
- Do no work in `render` except drawing.
- Do not log or write to storage in every frame. Each log line is written to a file.

## Native mods

Events, patches, API calls and frame callbacks are measured without extra code. Hooks that you install yourself are not. Mark them with a section from the experimental [native services](../experimental/native-services.md#optional-profiling-feed).

The [measurement reference](https://github.com/DooDesch-Mods/MMORPGTycoon2-Profiler/blob/main/docs/measurements.md) lists what the numbers contain and what they leave out.

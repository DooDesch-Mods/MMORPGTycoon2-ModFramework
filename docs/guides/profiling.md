---
title: Profile a mod
---

# Profile a mod

[MT2 Profiler](https://github.com/DooDesch-Mods/MMORPGTycoon2-Profiler) shows what your mod costs per frame. It is a separate mod. You do not have to change your code, because the Framework measures every call into a mod by itself.

1. Install MT2 Profiler and restart the game.
2. Load a world, open **Mods...**, select **MT2 Profiler** and choose **Open**.
3. Click your mod. The list shows each callback with file and line, and each API call.
4. For a longer test choose **Start recording**, close the window and play. Then choose **Stop recording** and **Save report**.

Reports are stored in `data/doodesch.profiler/reports` of the Framework profile.

## Read the result

At 60 FPS a frame has 16.7 ms for the game and all mods together. Below 0.5 ms per frame a mod is fine. From 2 ms it is heavy. A single frame above about 8 ms can be a visible stutter.

If your mod is too expensive:

- Do less in `update`. It runs every frame. Count the `dt` values and do the work once per second, or react to an event.
- Keep results of `mt2.objects.list` instead of asking again in the same frame.
- Do not log in every frame. Each line is written to a file.

## Native mods

Events, patches, API calls and frame callbacks are measured without extra code. Hooks that you install yourself are not. Mark them with a section from the experimental [native services](../experimental/native-services.md#optional-profiling-feed).

The [measurement reference](https://github.com/DooDesch-Mods/MMORPGTycoon2-Profiler/blob/main/docs/measurements.md) lists what the numbers contain and what they leave out.

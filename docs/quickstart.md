---
title: Create your first mod
---

# Create your first mod

You will put a window into the game, change its text and reload it while the game runs. You need the Steam version of the game and a text editor.

## Install the Framework

1. Download `MT2Framework-SDK-<version>-windows-x64.zip` from [GitHub Releases](https://github.com/DooDesch-Mods/MMORPGTycoon2-ModFramework/releases) and extract it outside the game folder.
2. Open `mt2fw/MT2FW-Helper.exe`.
3. Select your Steam game and an empty folder as profile. The profile holds your mods, their settings and separate saves.
4. Choose **Install framework**.

![The helper with installation and profile controls](public/media/helper-install.png)

Did you install the Framework with Vortex already? Then skip step 4 and select `mt2fw-profile` in the game folder as profile.

## Create the mod

Choose **Create a mod**, then **Hello MT2**. Enter an ID such as `yourname.hello` and select the `mods` folder of your profile.

![The mod creation controls of the helper](public/media/helper-create.png)

On the command line it is one command:

```powershell
mt2fw new yourname.hello C:/MT2Mods/default/mods/yourname.hello
```

## See it in the game

Start the game through Steam. The **Hello MT2** window appears. Load a world, and it shows the world's name.

![The first Lua mod in the game](public/media/first-mod.png)

## Change it

1. Open `main.lua` in the folder of your mod.
2. Replace the first line with `local message = "My first MT2 mod!"` and save.
3. Press **F10** in the game, select your mod and choose **Reload Lua**.
4. Close the Mods window. The new text is there.

![The changed text after reloading](public/media/edited-mod.png)

If your code has an error, the old version keeps running and the Mods window shows file and line.

## Share it

**Check mod** finds mistakes, and **Pack mod ZIP** creates the file for other players. They install it with Vortex or with **Install mod ZIP** in the helper.

```powershell
mt2fw check C:/MT2Mods/default/mods/yourname.hello
```

```powershell
mt2fw pack C:/MT2Mods/default/mods/yourname.hello C:/MT2Mods/hello-1.0.0.zip
```

## Next

- [Change game values](guides/change-game-values.md) needs one line of code per value: prices, limits, texts, icons.
- [What you can mod](guides/what-you-can-mod.md) lists what is possible today.
- [How mods work](guides/how-mods-work.md) explains events, handles and which call goes where. Read it before your first own mod.
- The [cookbook](guides/cookbook.md) has complete mods to copy.
- Something does not work? See [Troubleshooting](guides/troubleshooting.md).

🛟 **Need help or found a bug?** Get support at [support.doodesch.de/modframework](https://support.doodesch.de/modframework).

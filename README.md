# Native Fullscreen (Wine/Proton/Hyprland)

A [Geode](https://geode-sdk.org) mod for Geometry Dash that makes fullscreen sharp and
screen-filling when you play on Linux through Wine or Proton (tested on Fedora + Hyprland).

![logo](logo.png)

![Geometry Dash running fullscreen at native 3440x1440 on an ultrawide under Proton with this mod](screenshots/fullscreen.png)
*Fullscreen at native 3440x1440 on an ultrawide, through Proton on Hyprland.*

## The problem

When Geometry Dash goes fullscreen it asks Windows to change the display resolution
(on my machine it asked for **720x400**). Wine/Proton can't really change your monitor's
mode, so it fakes it: the game renders at that tiny resolution and Wine stretches it to
the screen. That's why the game looks grainy, and on a monitor with a different aspect
ratio (like an ultrawide) it doesn't fill the screen. It only happens on some launches,
depending on which mode the game asks for.

## What the mod does

- Turns every display resolution change the game asks for into a no-op, so the game
  always renders at your monitor's native resolution. Switching back to native is let through.
- Loads early (before the game window exists) so it also catches the switch at startup.
- While fullscreen, keeps the window covering exactly the monitor it's on.

Both parts can be turned off in the mod's settings.

**Windowed mode still works.** The mod only fixes fullscreen. To play in a window, turn
**Windowed** on in GD's Settings → Graphics and the mod stays out of the way. Use GD's own
setting for this, not your window manager's fullscreen key (like SUPER+F on Hyprland):
GD's fullscreen claims the whole monitor, and GD will just switch it back on.

## Install

### 1. Install Geode (skip if you already have it)

Geode is the mod loader. Install it for the Windows version of Geometry Dash, which is what
Steam runs through Proton: follow the Linux instructions at <https://geode-sdk.org/install>.
When it works you'll see a **Geode** button in GD's main menu.

### 2. Download the mod

Grab `palmtree.native-fullscreen.geode` from the latest [release](../../releases/latest).

### 3. Put it in your mods folder

The folder is `geode/mods` inside your Geometry Dash install. To find it:
Steam → right-click Geometry Dash → **Manage** → **Browse local files**, then open `geode/mods`.

The default Steam location is:

```
~/.local/share/Steam/steamapps/common/Geometry Dash/geode/mods/
```

From a terminal:

```sh
cp ~/Downloads/palmtree.native-fullscreen.geode \
   ~/.local/share/Steam/steamapps/common/"Geometry Dash"/geode/mods/
```

### 4. Turn off other fullscreen fixes

If you have **Linux Fullscreen Fix** (alfakynz), disable it in Geode's mod list or move it out
of the mods folder. Both mods resize the window and will fight each other.

### 5. Launch and turn on fullscreen

Start GD, go to **Settings → Graphics**, and make sure **Windowed** is off. Restart the game once.
In Geode's mod list you should see **Native Fullscreen (Wine/Proton/Hyprland)** enabled.

### Checking it works

Open the newest log in `geode/logs/`. You should see a line like:

```
[Native Fullscreen (Wine/Proton/Hyprland)]: Blocked display mode change to 720x400 (staying at native resolution)
```

### Settings

- **Block resolution changes** (on): the actual fix. Needs a restart after changing.
- **Keep window fitted** (on): while fullscreen, snaps the window back to cover the monitor if the compositor moves or resizes it.

Built for Geode 6.1.0 and Geometry Dash 2.2091 (the Windows build, run through Wine/Proton).

## Building

Needs the Geode SDK and CLI. On Linux you can cross-compile with `geode sdk install-linux`
plus clang, lld, cmake and ninja:

```sh
geode build -p win
```

## Note

This mod was written with heavy help from an AI coding assistant, so it isn't submitted
to the Geode index (which doesn't accept mostly AI-generated mods). Install it manually from Releases. (yeah, sorry I do not know c++ so ai it is)

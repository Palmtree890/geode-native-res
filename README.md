# Native Fullscreen (Wine/Proton/Hyprland)

A [Geode](https://geode-sdk.org) mod for Geometry Dash that makes fullscreen sharp and
screen-filling when you play on Linux through Wine or Proton (tested on Fedora + Hyprland).

![logo](logo.png)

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

## Install

1. Download `palmtree.native-fullscreen.geode` from [Releases](../../releases).
2. Put it in `Geometry Dash/geode/mods/`.
3. Disable **Linux Fullscreen Fix** if you have it; the two mods fight over the window.

Built for Geode 6.1.0, Geometry Dash 2.2091 (Windows build, run through Wine/Proton).

## Building

Needs the Geode SDK and CLI. On Linux you can cross-compile with `geode sdk install-linux`
plus clang, lld, cmake and ninja:

```sh
geode build -p win
```

## Note

This mod was written with heavy help from an AI coding assistant, so it isn't submitted
to the Geode index (which doesn't accept mostly AI-generated mods). Install it manually from Releases. (yeah, sorry I do not know c++ so ai it is)

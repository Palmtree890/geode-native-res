# Native Fullscreen (Wine/Proton/Hyprland)

On Linux (Wine, or Proton through Steam), when Geometry Dash goes fullscreen it asks for a display
resolution change. Wine fakes that by rendering at the smaller resolution and
upscaling it, so the game looks grainy, and on a screen with a different aspect
ratio (like an ultrawide) it doesn't fill the screen.

This mod:
- turns every display resolution change into a no-op, so the game always renders at your monitor's native resolution
- while fullscreen, keeps the window covering exactly the monitor it is on

Disable **Linux Fullscreen Fix** if you have it, the two mods fight over the window.

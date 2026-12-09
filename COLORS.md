# Color Palette

TruDE uses a pure-black OLED dark palette with a light-orange accent. The
canonical colors are shared by the native bar, native lock screen, Foot, Hyprland, Mako,
greetd, Qt, btop, micro, superfile, and the terminal UI tools. GTK apps use the
system dark and orange accent preference; Qt apps use the exact custom palette
from this specification.

## Core Palette

| Role | Color | Usage |
| --- | --- | --- |
| Window background | `#000000` | Main windows, terminal background, bar background |
| Raised surface | `#1f1f22` | Inputs, cards, active surface blocks |
| Primary text | `#f0f0f2` | Normal foreground and labels |
| Muted text | `#8e8e96` | Disabled, secondary, and inactive content |
| Accent | `#ffbe6f` | Selection, focus, active borders, highlights |
| Strong accent | `#ffa348` | Hovered or emphasized accent states |
| Text on accent | `#000000` | Foreground placed on the orange accent |

## Surfaces and Borders

The native bar uses a stepped set of deep charcoal surfaces to separate
adjacent modules against the pitch-black background.

| Role | Color | Bar name |
| --- | --- | --- |
| Base background | `#000000` | `bar_bg` / `bg0` |
| Raised background 1 | `#141416` | `bg1` |
| Raised background 2 | `#1f1f22` | `bg2` |
| Raised background 3 | `#2b2b2f` | `bg3` |
| Raised background 4 | `#37373c` | `bg4` |
| Elevated control | `#323237` | hover / elevated surfaces |
| Subtle border | `#3a3a40` | Terminal UI borders |
| Visible border | `#48484f` | Bar tooltips and tray menu |
| Translucent border | `#ffffff26` | Hyprland inactive borders |
| Muted hover text | `#b0b0b8` | Bar hover foreground |

## Status Colors

| Role | Color | Usage |
| --- | --- | --- |
| Warning | `#f0d455` | Updates and elevated resource usage |
| Critical | `#f26d6d` | Critical resource usage, errors, and screen sharing |
| Success | `#6ec97f` | Power-saving and positive states |
| Info / Recording | `#6ea0f5` | Recording and transcribing indicator states |

## Terminal ANSI Colors

Foot uses a pure black `#000000` background with OLED-balanced ANSI colors.

| ANSI color | Regular | Bright |
| --- | --- | --- |
| Black | `#2b2b2f` | `#7a7a82` |
| Red | `#f26d6d` | `#ff8a8a` |
| Green | `#6ec97f` | `#8ee09c` |
| Yellow | `#ffbe6f` | `#ffd394` |
| Blue | `#6ea0f5` | `#91b8ff` |
| Magenta | `#c58bf2` | `#d9afff` |
| Cyan | `#64c7ba` | `#88dfd3` |
| White | `#e4e4e8` | `#ffffff` |

The Foot selection and cursor use `#ffbe6f` with `#000000` foreground text.

## Component Mapping

- **Native bar:** Defines the complete surface, text, accent, and status
  palette in `scripts/bar/bar.c` and `scripts/bar/tray-menu.c`.
- **Foot:** Uses `#000000` and `#f0f0f2` as its base, with orange selections
  and the ANSI palette above in `configs/foot/foot.ini`.
- **Hyprland:** Uses an active border gradient from `#ffbe6f` to `#ffa348` and a
  `#ffffff26` inactive border in `configs/hypr/hyprland.lua`.
- **Native lock screen:** Reads `~/.config/TruDE/theme.env` with pure-black
  `#000000` background, `#141416` input fill, primary and muted text, and
  accent/warning/critical outlines in `scripts/lock/lock.c`.
- **GTK:** Uses the system `orange` accent preference for GTK apps that support
  system accent colors, set by `install.sh`.
- **Qt:** Uses the pure-black OLED palette with exact `#ffbe6f` accent and
  `#ffa348` link color in `configs/qt6ct/colors/TruDE.conf`.

## Format Conventions

Different applications express the same colors differently:

- CSS and GTK: `#ffbe6f`
- Foot: `ffbe6f`
- Hyprland: `rgb(ffbe6f)`
- Hyprland with alpha: `rgba(ffffff1a)`
- Mako with alpha: `#ffbe6fff`
- Qt ARGB: `#ffffbe6f`

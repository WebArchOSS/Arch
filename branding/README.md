# branding

Project Arch's logo, in every form the rest of the repository and its documentation need. Distinct from `resources/`, which holds runtime application assets (icons compiled into the app itself, ArchSearch front-end templates); this directory is for representing the project, not for anything the built browser loads at runtime.

## Files

Two logo families, three background variants each, two formats each: 12 files total.

| | Default | Transparent | Squircle |
|---|---|---|---|
| **Standalone** (icon only) | `arch.svg` / `arch.png` | `arch-transparent.svg` / `.png` | `arch-squircle.svg` / `.png` |
| **Wordmark** (icon + "Arch" text) | `arch-wordmark.svg` / `.png` | `arch-wordmark-transparent.svg` / `.png` | `arch-wordmark-squircle.svg` / `.png` |

- **Standalone** is the icon alone; **wordmark** pairs it with the project name as text. Use the wordmark wherever there's room for it (README headers, the docs site, marketing) and the standalone mark wherever space is tight (favicons, app icons, a toolbar mark).
- **Default** has its own background; **transparent** drops that background, for placing the mark over something else (a colored header, a dark-mode page). **Squircle** wraps the standalone or wordmark mark in the rounded-square shape most platforms expect from an app icon (iOS, Android adaptive icons, macOS).
- **SVG** is the source of truth: use it for anything that scales (the website, documentation, print). **PNG** (each rasterized from its SVG) is for contexts that don't support SVG.

## Where these get used

- The root `README.md` and `docs/README.md` display the wordmark at the top.
- `resources/` will eventually derive the actual per-platform app icon sets (`.ico` for Windows, `.icns` for macOS, the various fixed PNG sizes Android and iOS each require) from `arch-squircle.svg`, once a platform wrapper exists to need them; see `resources/README.md`.

## Guidelines

Nothing formal yet (no press kit, no minimum clear-space rule, no prohibited-alterations list). Until Project Arch has outside contributors or press using the mark independently, treat "use the right variant for the context" above as the whole policy.

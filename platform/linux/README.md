# platform/linux

Linux UI wrapper, targeting Fedora, Ubuntu, Linux Mint, Arch Linux, and other major distributions.

## Planned shape

- GTK is the natural default (it's what Firefox uses, has first-class support across every distribution the PRD names, and pairs with GTK's own X11/Wayland backend selection rather than this project needing to pick one itself). Qt is a reasonable alternative if a more native look on KDE-based distributions matters more than following Firefox's precedent; this hasn't been decided yet.
- Rendering surface: an X11 window or Wayland surface (via whichever windowing backend GTK/Qt selected) handed to `engine/renderer/gl` or `engine/renderer/vulkan`.
- `platform/bsd` will likely end up a thin variant of this rather than fully separate code, since BSD systems use the same X11/Wayland plus GTK/Qt ecosystem; see that platform's README.

## Why this is still a placeholder

Checked in this sandbox specifically before deciding: X11 development headers are present, but neither GTK nor Qt is installed (`pkg-config --list-all` confirms this), and there's no network access to install either. Raw Xlib without a real widget toolkit isn't what a real browser UI wrapper would be built from (no buttons, menus, or text layout without reimplementing all of it from scratch), so writing code against it wouldn't represent this piece honestly, even though this is the one platform sharing an OS with the sandbox itself.

`.github/workflows/debug-build.yml` and `release-build.yml` now install `libgtk-3-dev` (and `libgl-dev`/`libvulkan-dev`, for the matching renderer backend) on the Linux CI runner, so real GTK code written from here on gets an actual compile check automatically. That still needs the code itself, and this repository to actually exist on GitHub for those workflows to run against; see `engine/renderer/README.md`'s closing note for more on that second part.

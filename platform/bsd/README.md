# platform/bsd

BSD UI wrapper, covering FreeBSD, OpenBSD, and NetBSD.

## Planned shape

- The same X11/Wayland plus GTK-or-Qt approach as `platform/linux` (see that README): BSD systems generally use the identical windowing and toolkit ecosystem Linux distributions do, so this is more likely to end up sharing UI code with `platform/linux` behind a thin per-OS layer (build configuration, POSIX API differences, packaging) than to need a fully separate UI implementation.
- Rendering surface: same as Linux, `engine/renderer/gl` or `engine/renderer/vulkan` depending on what's available.

## Why this is still a placeholder

For the same reason as `platform/linux`: this sandbox has X11 headers but no GTK or Qt installed, and no network access to install either, so there's no real toolkit to write against yet even setting aside that this isn't a BSD system to begin with. This is arguably closer to done than the other platform wrappers in the sense that it may end up being mostly a thin variant of Linux's, once that exists for real.

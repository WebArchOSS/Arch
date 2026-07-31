# platform/macos

macOS UI wrapper, written in Objective-C or Objective-C++.

## Planned shape

- AppKit (`NSWindow`, `NSViewController`, `NSView`), the standard native UI framework for a macOS desktop application; this is what the PRD's Objective-C/Objective-C++ language choice implies.
- Rendering surface: a `CAMetalLayer`-backed `NSView` handed to `engine/renderer/metal`.
- "Longest realistic backward-compatibility length" (per the PRD) is mostly a question of which macOS SDK deployment target to build against and which AppKit APIs to avoid, rather than a fork in the UI code itself, similar to how Windows's legacy profile is handled.

## Why this is still a placeholder

AppKit and Metal both need a real Mac to write against meaningfully and an Xcode toolchain to compile and run anything against them; this was built in a sandboxed Linux container with neither, and no network access to obtain either. Untestable, unrunnable Objective-C++ typed out on faith wouldn't be a real contribution here.

No CI workflow changes are needed here first, unlike the Linux side: GitHub's `macos-latest` runners already ship Xcode command line tools, and are real Apple Silicon hardware with a real (if modest) GPU, so Metal rendering specifically could be checked for genuinely correct output there, not just a successful compile. What's missing is the code itself, and this repository actually existing on GitHub for `debug-build.yml`/`release-build.yml` to run against.

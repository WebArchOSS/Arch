# platform/windows

Windows UI wrapper, covering Windows 10/11 and the Windows 7 through 8.1 legacy profile.

## Planned shape

- Raw Win32 API (`CreateWindowEx`, a standard message loop) rather than WPF or a .NET-based UI: WPF requires a .NET Framework version newer than what ships on some of the older targeted systems, and the PRD's "does not consume excessive RAM or CPU cycles" goal points toward the same lightweight, no-framework-overhead approach Chromium and Firefox both take on Windows.
- Rendering surface: a `HWND`'s device context handed to `engine/renderer/d3d`, per the platform/backend pairing in `docs/ARCHITECTURE.md`.
- Windows 7/8.1 (the legacy profile) and Windows 10/11 likely share the same Win32 code path; the legacy/primary split in the PRD is more about which Windows SDK version and DirectX feature level is targeted at compile time than about separate UI code.

## Why this is still a placeholder

Writing and, more importantly, verifying real Win32 UI code needs an actual Windows machine (or at least a Windows CI runner) with the Windows SDK installed. This was built in a sandboxed Linux container with none of that and no network access to obtain it, so anything written here couldn't be compiled or run, only typed out and hoped for. That's not a bar this project holds other pieces to, so it doesn't hold this one to it either.

Unlike the Linux side, no CI workflow changes are needed here first: GitHub's `windows-latest` runners already ship a full Windows SDK, and WARP (Windows' built-in software Direct3D rasterizer, explicitly positioned by Microsoft for CI use) needs no separate install either, just code that requests it. What's missing is the code itself, and this repository actually existing on GitHub for the already-configured `debug-build.yml`/`release-build.yml` to run against.

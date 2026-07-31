# engine/renderer

Native rendering pipeline. Backend selection happens per platform: gl/, vulkan/, metal/, d3d/.

## Status

- `include/archrender/display_list.h`, `src/display_list.cpp`: a real, tested, backend-agnostic display list. Draw calls (`DrawRect`, `DrawText`, `DrawImage`) and state changes (`PushClip`/`PopClip`, `PushTransform`/`PopTransform`, `PushOpacity`/`PopOpacity`) recorded through a builder that checks every push has a matching pop, plus 2D affine transform composition. This is the boundary a real GPU backend sits behind: layout would build one of these, and a backend would walk it and issue the actual draw calls.
- `gl/`, `vulkan/`, `metal/`, `d3d/`: still placeholders, deliberately. Each needs a real GPU, a real display server (to create a window/surface), and platform-specific SDKs (Vulkan/Metal/DirectX headers and a working driver) to write and verify anything meaningful. This was built in a sandboxed Linux container with no GPU, no display server, and no network access to install those SDKs even if the hardware were there, so writing "real" code against those APIs here would be unverifiable at best and fabricated at worst.

  This is now less of a dead end than it sounds: `.github/workflows/debug-build.yml` and `release-build.yml` install `libgl-dev`, `libvulkan-dev`, and `mesa-vulkan-drivers` on the Linux runner, which provides llvmpipe and lavapipe, software (CPU-based) implementations of OpenGL and Vulkan. Since GitHub's `ubuntu-latest` runners have no real GPU either, those are what actually answer at runtime there, meaning real rendering output can be checked for correctness, not just compiled. Windows and macOS runners need no equivalent CI change: WARP (a software Direct3D rasterizer built into Windows itself, explicitly positioned by Microsoft for CI use) and `macos-latest`'s real GPU hardware are both already available. What's still missing is the code itself, and a live repository somewhere for these workflows to actually run against; see the note at the end of this file.

See `tests/engine/renderer/display_list_tests.cpp` for the behavior this is actually verified against, including the transform composition math (verified with concrete point transformations, not just structural checks) and every unbalanced-push-without-pop error case.

## The remaining gap

CI being ready doesn't run itself: these workflows only execute once this repository exists somewhere GitHub Actions can see it. That hasn't happened yet either (this project has existed only as a local git history handed over as a zip archive, not as a pushed GitHub repository). Once it's live, real `gl`/`vulkan` code written from here on gets an actual, automatic compile-and-render check on every push, closing the same "write it, then verify it" loop the rest of this codebase already holds itself to, just on a push-and-wait cycle instead of an instant local one.

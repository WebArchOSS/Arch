# engine/renderer

Native rendering pipeline. Backend selection happens per platform: gl/, vulkan/, metal/, d3d/.

## Status

- `include/archrender/display_list.h`, `src/display_list.cpp`: a real, tested, backend-agnostic display list. Draw calls (`DrawRect`, `DrawText`, `DrawImage`) and state changes (`PushClip`/`PopClip`, `PushTransform`/`PopTransform`, `PushOpacity`/`PopOpacity`) recorded through a builder that checks every push has a matching pop, plus 2D affine transform composition. This is the boundary a real GPU backend sits behind: layout would build one of these, and a backend would walk it and issue the actual draw calls.
- `gl/`, `vulkan/`, `metal/`, `d3d/`: still placeholders, deliberately. Each needs a real GPU, a real display server (to create a window/surface), and platform-specific SDKs (Vulkan/Metal/DirectX headers and a working driver) to write and verify anything meaningful. This was built in a sandboxed Linux container with no GPU, no display server, and no network access to install those SDKs even if the hardware were there, so writing "real" code against those APIs here would be unverifiable at best and fabricated at worst. This needs a real development machine (or at minimum a real GPU-enabled CI runner) to do honestly.

See `tests/engine/renderer/display_list_tests.cpp` for the behavior this is actually verified against, including the transform composition math (verified with concrete point transformations, not just structural checks) and every unbalanced-push-without-pop error case.

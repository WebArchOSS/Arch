# platform/android

Android UI wrapper, covering SDK 26 through SDK 37 primary and SDK 8 through SDK 25 legacy profiles.

## Planned shape

- Kotlin for the UI layer (`Activity`, `View`), matching current standard Android development practice; the original PRD doesn't pin down Android's UI language the way it does for macOS/iOS, so this is a recommendation rather than something already decided. Java remains a fallback for anything that needs to run on the oldest legacy devices if a specific Kotlin stdlib feature ever turns out not to support them (unlikely in practice, but worth checking against the actual minSdk once this is built).
- The UI layer talks to the C++ engine through JNI, same shape as any NDK-based Android app.
- Rendering surface: a `SurfaceView` or `TextureView`. The primary profile (SDK 26+, Android 8+) can offer `engine/renderer/vulkan`, since Vulkan support starts around API 24; the legacy profile (SDK 8-25) needs `engine/renderer/gl`, since Vulkan isn't available that far back.

## Why this is still a placeholder

A real Android UI wrapper needs the Android SDK and NDK to compile against and either a physical device or an emulator (which itself needs the SDK's system images) to run and verify anything. This was built in a sandboxed Linux container with none of that installed and no network access to obtain it.

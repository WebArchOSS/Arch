# platform/ios

iOS UI wrapper, written in Swift or Objective-C, covering iOS 8 up to iOS 26.1.

## Planned shape

- UIKit (`UIWindow`, `UIViewController`, `UIView`), the standard native UI framework for an iOS application.
- Rendering surface: a `CAMetalLayer`-backed `UIView` handed to `engine/renderer/metal`, same pairing as macOS.
- A real language-version constraint worth flagging now, before it becomes a surprise later: Swift's ABI wasn't stable until iOS 12.2, and Swift itself only shipped from iOS 7 onward. Targeting the PRD's oldest hardware (iPhone 5s, 2015-era iPads, which can run iOS 8 through roughly iOS 12/13 depending on the specific device) realistically means the legacy end of this range needs to be Objective-C, not Swift, or needs to statically embed the Swift runtime, which then affects the app's size and startup time on exactly the low-end hardware the PRD says to optimize for. The primary/current end of the range (recent iOS) can reasonably be Swift throughout.

## Why this is still a placeholder

UIKit and Metal both need a real Mac with Xcode and an iOS SDK (the simulator still requires Xcode; a physical device requires one too, plus provisioning) to write against meaningfully. This was built in a sandboxed Linux container with none of that and no network access to obtain it.

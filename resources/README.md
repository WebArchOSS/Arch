# Resources

Shared, cross-platform assets: application icons at each required resolution, and any static templates used by the ArchSearch front end.

The actual project logo (source SVGs, every variant) lives in `branding/`, not here. Once a platform wrapper exists to need real app icons, they get derived from `branding/arch-squircle.svg` and placed here (or under the relevant `platform/<os>/` directory, per the note below).

Platform-specific resource compilation, such as an Android manifest, an iOS Info.plist, or a Windows resource file, stays under the relevant `platform/<os>/` directory instead of here, since those formats are tied to that platform's build tooling.

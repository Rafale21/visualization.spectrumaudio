# Apple build status

Experimental source support only. No Apple binary has been validated in Kodi. Android ARM64 binaries cannot run on Apple devices.

CMake selects OpenGLES for iOS, iPadOS and tvOS (including Kodi's darwin_embedded configuration), and desktop OpenGL for macOS. The renderer uses Kodi's GL headers. The manual Build Apple ZIPs workflow compiles and links the add-on against pinned Piers headers, checks the Mach-O architecture and verifies three entry points. It targets devices, not simulators.

To reproduce on a Mac with matching Xcode SDKs, run from the project root with SDK pointing to the Kodi include directory described in BUILD.md.

```bash
bash scripts/apple-check.sh "$SDK" iphoneos arm64
bash scripts/apple-check.sh "$SDK" appletvos arm64
bash scripts/apple-check.sh "$SDK" macosx arm64
bash scripts/apple-check.sh "$SDK" macosx x86_64
```

The manual workflow uploads experimental ZIPs to Actions artifacts. It bypasses CMake and does not provision devices or provide distribution signatures. Before advertising support, build through Kodi's binary add-on toolchain, confirm the platform and library in addon.xml, verify embedding and signing with the Kodi team, and run TESTING.md on real devices. Include a physical Apple TV for tvOS. Check shader compilation, scrolling and audio under sustained load.

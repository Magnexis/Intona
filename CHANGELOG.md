# Intona release notes

Each version links to its original downloads and installation instructions. Dates use UTC.

## [0.4.2](https://github.com/Magnexis/Intona/releases/tag/v0.4.2) · 20 December 2026

### Intona branding and MIT license

- The Windows desktop app, VST3 and browser editor now share the ribbon logo, custom wordmark and version label. Studio and Web also have updated file controls and a matching tab icon.
- Windows Studio and the VST3 binary include the new icon and 0.4.2 file metadata.
- The [MIT license](LICENSE) covers Intona. Each download includes the license, with separate notices for the SDK, WebView2 and sample audio where applicable.
- Updated the [walkthrough](docs/walkthrough.gif), preset, meter, harmony and graph screenshots. Added [Studio](docs/studio.png) and [native plug-in](docs/vst3.png) captures.
- Added rendering checks for the toolbar and browser icon. The desktop self-test checks the embedded editor branding alongside playback and WAV generation.

**Upgrading.** Save your work, close the host and follow the [installation instructions](docs/Install.md). This release keeps the 0.4.1 audio engine, 14 presets, VST3 identifiers and graph format.

[Compare 0.4.1 with 0.4.2](https://github.com/Magnexis/Intona/compare/v0.4.1...v0.4.2)

## [0.4.1](https://github.com/Magnexis/Intona/releases/tag/v0.4.1) · 20 December 2026

### Vocal presets and pitch meter

- Choose from 14 factory sounds in the plug-in, desktop and browser editors. The ten additions are Pop Lead, Warm Verse, Bright Hook, Soft Ballad, Late Vibrato, Low Double, High Double, Open Fifth, Octave Stack and Neon Pulse.
- Click the preset name to open the picker. Settings that differ from the factory bank display **Custom**. Undo and Redo update the displayed name.
- The meter now draws evenly spaced, antialiased radial ticks around the detected note.
- The [preset guide](docs/Presets.md) gives timestamps for the 28-second listening tour. The release also includes a [silent walkthrough](docs/walkthrough.gif).

**Upgrade tip.** Close the DAW before replacing the VST3 bundle. Selecting a preset preserves key, scale, input range, Mix and graph edits. It replaces tracking, transpose, formant, tuning, vibrato and harmony settings. Save any custom sound first.

[Compare 0.4.0 with 0.4.1](https://github.com/Magnexis/Intona/compare/v0.4.0...v0.4.1)

## [0.4.0](https://github.com/Magnexis/Intona/releases/tag/v0.4.0) · 20 December 2026

### Studio, VST3 and Web

- Introduced the standalone Windows editor alongside the VST3 effect and self-contained browser editor. All three share the C++ pitch engine.
- Added Modern mode protection for brief slips on sustained notes, an input note and octave display, and an estimated output note.
- Added host playback controls in the plug-in. Audacity 4 uses a single Play / Pause button in its real-time effects window.
- Added linked peak protection on the processed signal. Bypass and zero Mix preserve the original level.
- Fixed an import issue so a failed replacement leaves the previous vocal available in Studio and the browser.

**Compatibility.** The real-time transport, live meter and graph were tested in Audacity 4.0.2. FL Studio and physical MIDI hardware were unavailable for testing. See the [measurement notes](Vocal-tests.md) for the vocal tests and their limits.

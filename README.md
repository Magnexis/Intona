![Magnexis Intona — vocal pitch correction](docs/intona.svg)

# Intona

Tune a solo vocal in real time, then draw corrections only where the performance needs them. Intona runs as a Windows VST3 effect, a standalone Windows editor, or a local browser app. All three use the same C++ pitch engine.

**[Download Intona 0.4.1](https://github.com/Magnexis/Intona/releases/tag/v0.4.1)** · [Setup](docs/Install.md) · [User guide](docs/Guide.md) · [Build from source](docs/Build.md) · [Test results](Vocal-tests.md)

![Studio in Auto Mode showing A4 and a 32-cent downward correction](docs/auto.png)

## Choose a version

| Workflow | Download | Start here |
| --- | --- | --- |
| Edit a vocal without a DAW | [Studio · Windows x64](https://github.com/Magnexis/Intona/releases/download/v0.4.1/Intona-Studio-0.4.1-win-x64.zip) | Extract the folder and run `Intona.exe`. |
| Tune a track in a DAW | [VST3 · Windows x64](https://github.com/Magnexis/Intona/releases/download/v0.4.1/Intona-VST3-0.4.1-win-x64.zip) | Copy the entire plug-in bundle, rescan and add a real-time track effect. |
| Work with a BandLab stem | [Browser editor](https://github.com/Magnexis/Intona/releases/download/v0.4.1/Intona-Web-0.4.1.zip) | Open the HTML in Chrome or Edge, process the vocal, then import the WAV back into your project. |

No Intona account is required. Audio processing takes place on your device. Windows binaries are unsigned. Studio requires Microsoft Edge WebView2 Runtime.

## Watch a phrase take shape

![Intona Studio selecting Pop Lead, playing a vocal and drawing a C4 target](docs/walkthrough.gif)

The seven-second clip shows **Pop Lead** in Studio, followed by a manual C4 target. The blue trace follows the singer and the amber line marks the edit.

## Find a sound

Click the preset name in the top strip. Try **Warm Verse** for a softer color, **Pop Lead** for faster correction, **Late Vibrato** for held notes or **Octave Stack** to layer a chorus. [Explore all 14 presets](docs/Presets.md) or [download the audio comparison](https://github.com/Magnexis/Intona/releases/download/v0.4.1/Intona-Listening-Example.zip).

<details>
<summary>View the preset menu</summary>

![The 14 factory presets in Studio](docs/presets.png)

</details>

## Tune a phrase

1. **Start with the voice alone.** Choose a dry vocal before reverb or doubling. Set the song key and scale, or use Chromatic if you are still working out the melody.
2. **Play the phrase.** Watch the large input note, the estimated output note and the correction in cents. In Audacity 4, click **Play / Pause** between Undo and Redo in the real-time VST window.
3. **Shape the response.** Modern mode corrects drift on a sustained note and gives brief slips time to recover. Start at 12 ms. Raise Flex or Humanize to keep more variation, or try Classic at 0 ms for a hard snap.
4. **Edit exceptions.** Switch to Graph Mode and draw an amber target over the blue input trace. Unmarked sections keep automatic tuning. Save the graph separately from the audio in Studio and the browser.

![Graph Mode with a manually drawn pitch target](docs/graph.png)

## What to expect

Intona estimates pitch from one voice. It cannot separate a singer from a finished mix or always infer an intended note. Automatic and drawn corrections span up to three semitones before transposition. The VST3 reports about 15 ms of latency. Peak protection applies to the processed signal. Keep input gain below clipping.

The real-time transport and live meter were exercised in Audacity 4.0.2 on Windows. Other hosts can expose different controls. FL Studio testing is still pending. For setup, supported host behavior and troubleshooting, see the [installation guide](docs/Install.md).

<details>
<summary>Harmony and MIDI</summary>

Add two fixed-interval voices, learn a scale from MIDI notes or direct the lead with MIDI input. Harmony intervals stay fixed as the chords change. See the [control reference](docs/Guide.md).

![Harmony Player settings](docs/harmony.png)

</details>

## Development

The shared signal path lives in [Pitch.h](Pitch.h). [Panel.h](Panel.h) draws both editors. [Plugin.cpp](Plugin.cpp) hosts the VST3 processor and controller, [Web.cpp](Web.cpp) exposes the WebAssembly engine, and [Studio.cs](desktop/Studio.cs) embeds the offline editor on Windows.

See the [build and test instructions](docs/Build.md). When [reporting a bug](https://github.com/Magnexis/Intona/issues), include the version, host, sample rate, buffer size and steps to reproduce it. Keep private recordings out of public issues.

**Magnexis** · Independent audio software. Third-party terms are included with the [VST3 SDK notice](Steinberg-LICENSE.txt) and the Windows Studio package. The [listening example](Vocal-tests.md) is credited separately.

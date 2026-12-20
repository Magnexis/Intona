![Magnexis Intona — vocal pitch correction](docs/intona.svg)

# Intona · Free vocal pitch correction

Tune a solo voice automatically to a key and scale, then draw the notes you want to change. Intona is an open-source **VST3 plugin for Windows**, a **standalone vocal editor** and an **offline browser app**. All three use the same C++ pitch engine and process audio on your device.

[Visit Intona](https://magnexis.github.io/Intona/) · **[Try Studio in your browser](https://magnexis.github.io/Intona/studio.html)** · [Watch the walkthrough](#watch-a-phrase-take-shape) · [Hear the presets](#listen-before-choosing) · [Tune your first phrase](#tune-a-phrase) · [Troubleshooting](docs/Install.md#first-checks) · [Latest release](https://github.com/Magnexis/Intona/releases/latest)

## Download Intona 0.4.2

| Download | Best for | First step |
| --- | --- | --- |
| [Studio for Windows x64](https://github.com/Magnexis/Intona/releases/download/v0.4.2/Intona-Studio-0.4.2-win-x64.zip) | Editing a WAV without a DAW | [Extract the folder](docs/Install.md#windows-desktop) and run `Intona.exe`. |
| [VST3 for Windows x64](https://github.com/Magnexis/Intona/releases/download/v0.4.2/Intona-VST3-0.4.2-win-x64.zip) | Real-time tuning in a DAW | [Install the complete bundle](docs/Install.md#windows-vst3) and rescan your plugins. |
| [Web for Chrome or Edge](https://github.com/Magnexis/Intona/releases/download/v0.4.2/Intona-Web-0.4.2.zip) | Editing locally in a browser | [Extract and open](docs/Install.md#browser-and-bandlab) `Intona-Studio.html`. |

No account is required. Windows builds are unsigned. Studio requires .NET Framework 4.8 and WebView2. [Check your download](https://github.com/Magnexis/Intona/releases/download/v0.4.2/SHA256SUMS.txt) · [MIT license](LICENSE)

![Studio in Auto Mode showing A4 and a 32-cent downward correction](docs/auto.png)

## Set up your editor

**Windows Studio.** Extract the entire Studio archive and keep the DLLs beside `Intona.exe`. Choose **Open vocal** and wait for the pitch analysis to finish. Use **Play** to audition changes, **Save graph** to keep editable settings, and **Export WAV** to render a new take.

**[Audacity 4](docs/Install.md#audacity-4).** Open the track’s **Effects** panel and choose **Add effect → VST3 → Magnexis → Intona**. The real-time insert lets you pause and resume the project from the Intona toolbar. The separate Effect menu opens a dialog with a shorter Preview workflow. If Intona is missing, check the [plug-in scan paths](docs/Install.md#windows-vst3).

**[FL Studio](docs/Install.md#fl-studio-and-other-hosts).** After installing the VST3, scan for plugins and select Intona in a Mixer effect slot on the vocal track. This workflow still needs testing in FL Studio.

**[BandLab](docs/Install.md#browser-and-bandlab).** Export the solo vocal from the project start, including any silence before the first word. Open it in Studio or the browser, make your edits and import the new WAV at the same start time. Mute the original to avoid doubling. BandLab users work with exported stems.

<details>
<summary>Compare the VST3 and Studio controls</summary>

**VST3** · The host supplies the transport. This capture shows the plug-in running in the native test host with separate Play and Pause actions. Audacity 4 uses a combined button.

![Intona 0.4.2 VST3 with Play and Pause between Undo and Redo](docs/vst3.png)

**Studio and browser** · File selection, playback, MIDI, graph saving and WAV export sit below the shared editor.

![Intona Studio with Pop Lead and the file controls](docs/studio.png)

</details>

## Watch a phrase take shape

![Intona Studio selecting Pop Lead, playing a vocal and drawing a C4 target](docs/walkthrough.gif)

The short clip shows **Pop Lead** in Studio, followed by a manual C4 target. The blue trace follows the singer and the amber line marks the edit.

## Find a sound

Click the preset name in the top strip. Try **Warm Verse** for a softer color, **Pop Lead** for faster correction, **Late Vibrato** for held notes or **Octave Stack** to layer a chorus. [Explore all 14 presets](docs/Presets.md) or [download the audio comparison](https://github.com/Magnexis/Intona/releases/download/v0.4.2/Intona-Listening-Example.zip).

<details>
<summary>View the preset menu</summary>

![The 14 factory presets in Studio](docs/presets.png)

</details>

### Listen before choosing

The [listening ZIP](https://github.com/Magnexis/Intona/releases/download/v0.4.2/Intona-Listening-Example.zip) contains two comparisons. Open `Preset-comparison.wav` to hear the same phrase through all 14 presets in 28 seconds. Each excerpt starts two seconds after the previous one. For a dry reference, `Vocal-comparison.wav` plays the original, default and hard-tuned versions from the earlier 0.3.1 tests.

| Cue | Preset | Listen for |
| --- | --- | --- |
| 0 s | Default | The center of each sustained vowel |
| 8 s | Pop Lead | How quickly the melody settles after a note change |
| 14 s | Soft Ballad | More of the singer’s original movement |
| 16 s | Late Vibrato | Modulation that enters after the note begins |
| 18 s | Low Double | A quieter second voice one octave down |
| 24 s | Octave Stack | Upper and lower voices around the lead |

## Tune a phrase

1. **Start with the voice alone.** Choose a dry vocal before reverb or doubling. Set the song key and scale, or use Chromatic if you are still working out the melody.
2. **Play the phrase.** Watch the large input note, the estimated output note and the correction in cents. In Audacity 4, click **Play / Pause** between Undo and Redo in the real-time VST window.
3. **Shape the response.** Modern mode corrects drift on a sustained note and gives brief slips time to recover. Start at 12 ms. Raise Flex or Humanize to keep more variation, or try Classic at 0 ms for a hard snap.
4. **Edit exceptions.** Switch to Graph Mode and draw an amber target over the blue input trace. Unmarked sections keep automatic tuning. Save the graph separately from the audio in Studio and the browser.

![Graph Mode with a manually drawn pitch target](docs/graph.png)

### Read the meter

In the Auto Mode screenshot above, the singer is close to **A4**. The amber **−32 ct** means that Intona is shifting the vocal down by about a third of a semitone. Both labels can still read A4 because the singer and the corrected lead are nearest to the same note. **OUT** estimates the lead pitch from the applied shift. **Hold** freezes the display while the audio continues.

### Fix one drifting note

Suppose a phrase slides up to C4, holds briefly and falls flat just before the next word. If the slide sounds right, keep it. Play through the phrase once in the VST3 or open the vocal in Studio. Then follow these steps.

1. Open **Graph Mode** and find the blue trace. Use **Octave −** or **Octave +** if the pitch falls outside the visible rows.
2. Zoom in until you can distinguish the approach, the held vowel and the release. Turn on **Snap** and draw along C4 only where the vowel dips.
3. Play from just before the slide. If the correction catches the next syllable, erase the end of the amber line. Erasing restores automatic correction for that section.
4. Switch to **Auto Mode** to compare the same phrase without your drawn target. Return to Graph Mode before rendering if you want to keep the edit in the audio.

### Choose the right control

| What you hear | What to try | Why it helps |
| --- | --- | --- |
| The lead snaps to the wrong note | Check **Key** and **Scale**, then remove an unwanted target or draw the intended pitch | A melody can fit more than one key. Auto Key is a starting point. |
| A held note sounds too flat | Raise **Humanize** in Modern mode | Correction relaxes as the note continues. |
| Small bends disappear | Increase **Flex** or slow **Retune Speed** | The singer has more room to move near the target. |
| Breath or background noise triggers notes | Lower **Tracking** and isolate the voice | The detector requires a clearer repeating waveform. |
| Harmony sounds right on one chord and wrong on the next | Reduce **Harmony** level or mute an interval | The extra voices follow fixed intervals. |
| An octave layer sounds too bright | Try **Low Double** or reduce the formant shift | This changes the vocal color or the placement of the supporting voice. |

## Save and reopen a session

| Format | What it keeps | How to resume |
| --- | --- | --- |
| DAW project with the VST3 | Plug-in settings, graph mode, targets and captured trace | Reopen the project with Intona installed. Edits stay at their project times if a clip moves. |
| Studio or browser graph JSON | Settings, mode and pitch targets | Open the same source vocal first, then **Load graph**. The JSON contains no audio. |
| Exported WAV | The sound of the rendered take | Import it into a track. Keep the original and graph if you plan to revise the tuning. |

Studio and the browser accept mono or stereo audio up to 10 minutes and 200 MB. They export 16-bit PCM WAV at the audio context sample rate. Stereo detection uses the left channel. For consistent timing, keep the start of the take unchanged between edits.

## What to expect

Intona estimates pitch from one voice. It cannot separate a singer from a finished mix or always infer an intended note. Automatic and drawn corrections span up to three semitones before transposition. The VST3 reports about 15 ms of latency. Peak protection applies to the processed signal. Keep input gain below clipping.

The real-time transport and live meter were exercised in Audacity 4.0.2 on Windows. Other hosts can expose different controls. FL Studio testing is still pending. For setup, supported host behavior and troubleshooting, see the [installation guide](docs/Install.md).

<details>
<summary>Harmony and MIDI</summary>

Add two fixed-interval voices, learn a scale from MIDI notes or direct the lead with MIDI input. Harmony intervals stay fixed as the chords change. See the [control reference](docs/Guide.md).

![Harmony Player settings](docs/harmony.png)

</details>

### How we checked the sound

On 6,215 steady frames from 40 solo vocal recordings, median absolute distance to the nearest annotated semitone fell from **2.13 to 1.88 cents** with the updated Modern response. The share of frames within 15 cents fell slightly, from 99.05% to 98.89%. These clips informed development. The measurement excludes transitions and cannot tell whether a singer intended a slide or a different melody.

The [test notes](Vocal-tests.md) cover speech levels, dropout checks, host behavior and recording credits. Keep in mind that sample-peak protection cannot repair clipping already recorded at the microphone.

## Release notes

| Version | Highlights |
| --- | --- |
| [0.4.2](https://github.com/Magnexis/Intona/releases/tag/v0.4.2) | New Intona branding across Studio, VST3 and Web, refreshed walkthrough and MIT license |
| [0.4.1](https://github.com/Magnexis/Intona/releases/tag/v0.4.1) | Fourteen selectable presets, smoother meter ticks and a timed listening comparison |
| [0.4.0](https://github.com/Magnexis/Intona/releases/tag/v0.4.0) | Standalone Windows Studio, VST3 playback controls and sustained-note correction |

Read the [changelog](CHANGELOG.md) for upgrade guidance and the differences between versions. To verify a download, compare its SHA-256 hash with the entry in `SHA256SUMS.txt` from the same release.

## Documentation

| I want to… | Where to start |
| --- | --- |
| Get a natural sound or a hard snap | [Preset guide](docs/Presets.md) · [Control reference](docs/Guide.md#controls) |
| Correct a single note | [Graph Mode](docs/Guide.md#graph-mode) · [Save and reopen an edit](#save-and-reopen-a-session) |
| Understand the live display | [Pitch meter](docs/Guide.md#reading-the-meter) · [Vocal test results](Vocal-tests.md) |
| Upgrade or verify a build | [Installation](docs/Install.md) · [Changelog](CHANGELOG.md) · [Source build](docs/Build.md) |
| Reference Intona in research | [Citation and BibTeX](#cite-intona) · [Recording credits](Vocal-tests.md) |

## Development

The shared signal path lives in [Pitch.h](Pitch.h). [Panel.h](Panel.h) draws both editors. [Plugin.cpp](Plugin.cpp) hosts the VST3 processor and controller, [Web.cpp](Web.cpp) exposes the WebAssembly engine, and [Studio.cs](desktop/Studio.cs) embeds the offline editor on Windows.

See the [build and test instructions](docs/Build.md). When [reporting a bug](https://github.com/Magnexis/Intona/issues), include the version, host, sample rate, buffer size and steps to reproduce it. Keep private recordings out of public issues.

## Cite Intona

For a paper, project report or reproducible audio comparison, cite the version you used. The repository includes a machine-readable [CITATION.cff](CITATION.cff).

> Magnexis. (2026). *Intona* (Version 0.4.2) [Computer software]. [GitHub](https://github.com/Magnexis/Intona/releases/tag/v0.4.2).

<details>
<summary>BibTeX</summary>

```bibtex
@misc{magnexis_intona_042,
  author       = {{Magnexis}},
  title        = {Intona},
  year         = {2026},
  howpublished = {Computer software, version 0.4.2},
  url          = {https://github.com/Magnexis/Intona/releases/tag/v0.4.2}
}
```

</details>

If you use the example vocals, credit the [vocadito dataset](https://zenodo.org/records/5578807) separately. The [audio credits](Vocal-tests.md) list the creators, license and edits made to the excerpts.

---

## License and credits

Intona is available under the [MIT License](LICENSE). Copyright © 2026 Magnexis.

The [Steinberg SDK notice](Steinberg-LICENSE.txt) accompanies the VST3 package. The Windows app includes the Microsoft WebView2 license and notices. The example vocals remain under their [separate recording license](Vocal-tests.md).

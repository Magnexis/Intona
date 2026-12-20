# Intona user guide

Start with an isolated vocal. Keep an unprocessed copy. In Studio and the browser, open the vocal before loading a saved graph. Use headphones at a moderate level for the first pass.

## Reading the meter

The large note includes the octave of the detected input. OUT estimates the corrected lead from the current pitch shift. The amber arc shows correction in cents. It does not measure a second signal or the harmony voices. Hold freezes the readout. A dash indicates no pitched input or an inactive meter.

Modern mode waits for a sustained, centered note before protecting it from a shallow slip into the next semitone. It can wait up to 55 ms before accepting that neighboring target. Clear note changes pass through immediately to the retune filter. Select Classic for a tighter response without that protection. Intent is inferred from recent pitch and your scale. Draw a target when the intended melody differs.

## Working with a vocal

1. Import a vocal in the browser or play a phrase in the VST3. Use Wide for the first pass. Tracking at 50% is a good starting point. Higher values accept less periodic signals and may track noise. Lower values require clearer pitch.
2. Click Learn to select an input range from the recorded pitches. Auto Key estimates major or natural minor from pitch duration, first and final notes. Use at least three distinct notes and 0.6 seconds of pitched material. A single melody can fit several keys, so check the result. Learn Scale instead creates a Custom scale from stable pitch classes. These actions use the accumulated analysis, including previously played sections. For a new recording use a fresh instance or open a new file.
3. Transpose shifts the lead and both harmonies by up to one octave. Detune sets A4 in Hz. Harmony Player enables two additional pitch-shifted copies. In Harmony, adjust the fixed semitone intervals and shared gain. The default +4 and +7 create a major triad. Set either interval to zero to mute that part. These intervals do not follow chord changes. Output is normalized by total voice gain.
4. Natural Vibrato adjusts expression on sustained notes. Negative settings tighten the correction toward a flat pitch. Positive values put measured variation back. For synthetic modulation, open Vibrato and raise Depth above zero, then select the rate and onset delay. Ignore Vibrato smooths the pitch used to choose the target. Classic uses a faster correction curve and skips Flex and Humanize. Modern restores those controls. Advanced contains Correction and a formant shift switch.
5. Click the preset name to choose from 14 sounds or step through them with the arrows. Vary adjusts tuning strength, timing and expression within bounded ranges. The preset name follows the current settings. Unmatched settings display Custom. Auto Mode undo and redo retain up to 16 settings changes. Hold freezes the meter display only. Settings opens Advanced.

### Notes and MIDI

- Remove excludes the selected pitch from target selection. Bypass passes the incoming pitch dry. Amber piano keys indicate removal, blue indicates bypass. Use One octave for individual keys C2–B5, or All octaves for pitch classes. Reset flags clears individual overrides and bypass flags. Lock guards the keyboard and note tiles. The number above each note is its offset in cents from C.
- In a MIDI-capable VST3 host, route notes to the effect event input. In Chrome, Connect MIDI requests permission only on click. Alternatively, use Z S X D C V G B H N J M for C4 through B4 while MIDI to Notes or Learn MIDI is on.
- Click Learn MIDI, play a chord or notes, then Apply MIDI to build a custom scale. MIDI to Notes uses a single live target at a time. Latch retains the last released note. Manual graph targets take priority over MIDI. Browser live MIDI is for preview only. Save a learned scale or draw targets for repeatable WAV export. Hardware MIDI and DAW-specific routing have not been tested.

## Graph Mode

1. In the plug-in, play the vocal once to capture its blue pitch trace. Studio and the browser analyze a vocal on import. Select Input Type and Detune before analysis. Reopen the vocal to analyze it again with different settings.
2. Switch to Graph Mode. The white line follows playback. Use the page arrows or Follow to navigate, Zoom + or – for 1–32 second views, and Octave + or – to move the pitch range. The browser slider seeks audio. In the VST3, seek in the DAW.
3. Drag Draw across the desired notes to create an amber target. Snap rounds to the nearest chromatic semitone. Turn it off to draw slides and vibrato between notes. Drawing pauses Follow. Release a stroke to send it to browser preview.
4. Erase returns a section to automatic tuning. Clear all removes all targets. Undo and Redo retain eight edits while the editor stays open. Auto Mode temporarily ignores the graph without deleting it. The Active button bypasses the effect.
5. Studio and browser — Save graph downloads JSON with controls and targets, without audio. Open the same audio before Load graph. Opening another file clears targets. Export WAV renders the currently selected mode. VST3 — save the host project to retain the active mode, targets and captured trace. Version 1 states open in Auto Mode. Version 2 states and browser graph files retain their original controls and get defaults for new controls.

**Limits.** Graph time runs from project zero to 10 minutes, sampled every 10 ms. Outside that window, unmarked regions and erased sections use automatic tuning. Manual targets replace automatic speed, amount, scale and humanize on voiced frames, with 3 ms smoothing. Mix, Formant and bypass remain active. Drawn corrections are limited to ±3 semitones before transposition. Unvoiced audio stays dry. No independent time stretching or polyphonic separation.

The Windows editor requires an in-process VST3 component/controller connection. A missing link disables Graph Mode controls. Absolute DAW synchronization uses projectTimeSamples. Hosts without transport context use elapsed processed samples from activation. Edits stay at project times if a clip moves. The browser and plug-in use the same renderer and pitch engine. Keyboard amber marks excluded notes, while the graph uses amber for target pitch.

## Controls

- Select voice, key and scale in the top strip. Chromatic uses all notes. Click any piano key or note tile to copy the current scale into Custom and toggle that pitch class across octaves. Amber keys indicate excluded notes. Custom notes are absolute and ignore Key. All off leaves the signal dry.
- Drag vertically, with Shift for fine control. Arrow up/down adjusts the selected control. Browser left/right selects a control. Active toggles bypass. Reference covers A4 420–460 Hz. Formant varies grain playback rate over ±4 semitones to change vocal color. Mix blends delayed dry with processed audio.
- Try 0 ms Retune, 100% Correction, zero Flex and Humanize for hard tuning. For light correction try 40 ms, 85% Correction, 35% Flex and 25% Humanize. Flex preserves small deviations. Humanize relaxes sustained notes.
- Blue shows the detected input. OUT estimates the corrected note. Amber shows the correction in cents, with the arc capped at ±100. The in-process VST3 editor reads the processor directly.

## Implementation and limits

Pitch.h uses normalized squared difference correlation with a periodicity threshold, 5 ms analysis hops, semitone quantization and two overlapping pitch-synchronous grains. The formant control is approximate. No explicit glottal tracking or spectral envelope model. Auto correction is limited to ±3 semitones before vibrato or transposition. Each final voice is limited to one octave above or below the detected input, including MIDI, correction, transpose and harmony interval. Large shifts trade some formant preservation for more consistent volume. The plugin reports about 15 ms latency, plus host buffering. VST3 takes 32-bit float audio, mono or linked stereo with left-channel detection, block-level automation. Pitch processing is active at 8–384 kHz. Host state uses a versioned normalized parameter array. Skin.h generates the cached metal faceplate, dial textures and meter surround locally. Panel.h provides both editors' 900 × 536 drawing and hit testing. Text rendering and menus depend on the platform.

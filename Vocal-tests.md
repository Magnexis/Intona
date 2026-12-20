# Intona measurements

## 0.4.2 regression check

The updated WebAssembly build rendered the same two vocals through all 14 presets. Each of the 28 float audio files matched its 0.4.1 counterpart byte for byte. The rebuilt native VST3 also matched four earlier default renders covering two singers, ordinary speech and deliberately overloaded speech. The plug-in editor was rendered by the native test host. The Audacity results below refer to earlier builds.

## 0.4.1 preset comparison

The release ZIP includes Preset-comparison.wav. It cycles through all 14 presets in the order shown in the preset guide. Each take is the same short vocadito_1 phrase, trimmed and faded, with the same gain and a gap to make each slot two seconds. The graph screenshot and GIF show a pitch trace measured from vocadito_34. Both recordings share the vocadito attribution and license below.

All 14 preset renders were distinct for each of two singers. Peak levels stayed below 0.67 on those inputs. These are listening examples, not a guarantee of suitability for every voice or key.

## 0.4.0

Modern mode reduced median error from 2.13 to 1.88 cents across the 6,215 steady frames described below. The 90th percentile improved from 5.88 to 5.56 cents. The fraction within 15 cents dipped from 99.05% to 98.89%. The clips informed tuning and do not represent an independent evaluation. A synthetic test checks upward and downward 70-cent slips lasting 45 ms, sustained shifts and deliberate semitone steps.

The native and web processors matched sample for sample on two sung vocals and two speech levels. The overloaded speech peaked at 0.94. In Audacity 4.0.2, the real-time VST button started and paused a vocal in Auto Mode and resumed and paused it in Graph Mode. The meter displayed F3 and the graph captured the lower notes. FL Studio and physical MIDI hardware remain untested.

## 0.3.1 reference listening sample

Vocal-comparison.wav plays the same phrase three times, dry, 12 ms default VST3, then 0 ms hard correction through WebAssembly. One shared gain, short edge fades and half-second gaps preserve relative levels. Listen for the vowel transitions and consonants.

The excerpt (0.35 to 6.5 seconds of vocadito_1) and singing tests use [vocadito](https://zenodo.org/records/5578807) by Rachel Bittner, Katherine Pasalo, Juan José Bosch, Gabriel Meseguer Brocal and David Rubinstein under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The recording was trimmed and pitch processed as described above.

## Findings

- Audacity 4.0.2 Preview, Apply and export with the old build exposed repeated gaps. A stationary host timestamp triggered repeated delay resets. The native reproduction matched the unaffected export passage at 0.99999 correlation. At 44.1 kHz all 178 checked boundaries had 661 quiet samples. With the updated installed DLL and the same block timing, only the two already quiet in the source remained. A subsequent 44.1 kHz float Audacity export with the 12 ms build had zero full-scale samples across two singers and three speech levels, including overload. No new quiet intervals appeared at 579 block boundaries. Normal speech RMS fell 0.13 dB. The graph stayed blank during destructive preview. Use the realtime track effect for graph work.
- Detection now filters low rumble in the analysis path, favors continuous pitch and eases correction on uncertain consonants. Across 40 clips, the proportion of annotated voiced frames tracked within 50 cents rose from 96.39% to 97.15%. Detected errors above 10 semitones fell from 2,520 to 1,251.
- On 6,215 stable frames, local autocorrelation of rendered audio near the nearest annotated semitone gave median absolute errors of 17.43 cents dry, 3.24 at the previous 20 ms default, 2.13 at the new 12 ms default and 0.55 at 0 ms hard tuning. These clips informed tuning. This measures steady pitch, excludes transitions and does not establish intended melody or equivalence to Antares.
- [Speech sample](https://librosa.org/data/audio/5703-47212-0000.ogg) at normal level showed no gain surge. RMS changed by −0.12 dB in the new build. At a simulated 1.6 floating-point input peak, samples reaching full scale dropped from 2,585 to zero. The linked ceiling is a sample peak limit. It cannot repair input clipping or control downstream gain.
- Native and WebAssembly default renders matched sample for sample on two singing excerpts and normal and overloaded speech. FL Studio and Antares were unavailable.

Run the README build and CTest commands for the synthetic regression suite. HostCheck also accepts a DLL path followed by mono 44.1 kHz float32 input and output file paths for the stationary transport test.

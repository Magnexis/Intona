# Intona 0.4.2 installation and first session

Download the package for your workflow from [GitHub Releases](https://github.com/Magnexis/Intona/releases/tag/v0.4.2). The GitHub source archives contain code. Choose a named ZIP below for ready-to-run software. Extract all files before starting. These are unsigned Windows builds. To check a file, run `Get-FileHash .\Intona-Studio-0.4.2-win-x64.zip -Algorithm SHA256` and compare it with SHA256SUMS.txt.

[Windows Studio](#windows-desktop) · [VST3 installation](#windows-vst3) · [Audacity 4](#audacity-4) · [FL Studio](#fl-studio-and-other-hosts) · [Browser and BandLab](#browser-and-bandlab) · [Troubleshooting](#first-checks)

## Updating from 0.4.1

Save your DAW project and any Studio graphs before updating. Close the app and host, then replace only the package you use. Keep one VST3 installation. Open the new HTML file for the browser version. Look for **0.4.2** next to **Magnexis** in the top left. The pitch engine, preset settings and graph file format are unchanged.

Intona ships under the MIT license included in the archive. Keep the accompanying SDK and runtime notices with their respective packages. See Vocal-tests.md for the listening sample attribution.

## Windows desktop

1. Extract **Intona-Studio-0.4.2-win-x64.zip** to a writable folder. Keep the DLLs, license and notice alongside **Intona.exe**.
2. Run **Intona.exe**. Studio needs Windows x64, .NET Framework 4.8 and [Microsoft Edge WebView2 Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/). No DAW or local server is needed.
3. Choose **Open vocal**, select an isolated WAV and wait for analysis. Click **Play**. Choose the key and scale. Click the preset name in the top toolbar and try Pop Lead or Natural. Adjust Retune Speed. Use **Graph Mode** for individual phrases.
4. Choose **Export WAV** and select a new filename. Use **Save graph** to retain the settings and manual edits. The JSON contains no audio. Open the original audio before loading it again.
5. To update, close Studio and extract the new folder. To remove Studio, close it and remove its extracted folder. WebView2 retains local settings under `%LOCALAPPDATA%\Magnexis\Intona`. Keep your exported WAV and graph files separately.

## Windows VST3

1. Save your DAW session and exit the DAW. Extract **Intona-VST3-0.4.2-win-x64.zip**.
2. Copy **Intona.vst3** as a complete folder to `C:\Program Files\Common Files\VST3\` or use `%LOCALAPPDATA%\Programs\Common\VST3\` for a per-user install. Preserve the Contents folder. Keep one installation and back up the previous version before replacing it.
3. Start your 64-bit host and rescan plug-ins. If the effect is missing, verify the scan folder and the Microsoft Visual C++ x64 runtime. Use the graphical plug-in editor.
4. Insert **Magnexis → Intona** on a dry vocal. Existing sessions can recall older values. For the new 12 ms default, select Default with Intona's preset arrows or set Retune Speed manually.
5. To remove it, close the DAW and remove only the Intona.vst3 folder you installed. Rescan.

### Audacity 4

Go to **Edit → Preferences → Plugins** and add the parent VST3 folder if necessary. Rescan in **Effect → Plugin manager**. On the vocal track choose **Effects → Add effect → VST3 → Magnexis → Intona**. Use **Play / Pause** in the center toolbar. This works from Auto and Graph modes with the default Audacity 4 shortcut. For low voices, click **Octave −** in Graph Mode if the trace falls below the visible range.

The separate Effect menu opens a modal Apply dialog. Use Audacity's Preview there. Live metering and transport work best on a real-time track insert.

### FL Studio and other hosts

In FL Studio try **Options → Manage plugins → Find installed plugins**, then select Intona in a Mixer effect slot on the vocal insert. FL Studio was unavailable during testing.

Hosts supporting VST3 ITransportControl expose Play and Pause where permitted. Without that interface, Intona can send a shortcut to the owning Audacity 4 project window (P) or FL64 project window (Space and Pause). These follow host bindings, including remapped keys and toggle behavior. Use them during playback editing only. Avoid transport shortcuts while recording. Other unsupported hosts show disabled controls. The plug-in cannot override a host refusal.

## Browser and BandLab

Extract **Intona-Web-0.4.2.zip** and open **Intona-Studio.html** in Chrome or Edge. Use the desktop workflow above. If preview is unavailable on a file URL, run `python -m http.server 8765 --bind 127.0.0.1` from the extracted web folder and open http://127.0.0.1:8765/Intona-Studio.html. Stop the server with Ctrl+C.

For BandLab, export the isolated vocal from the project origin, process it in Intona and import the new WAV at the same origin. Mute the original to avoid doubling. This is a stem workflow. Intona does not load inside BandLab.

Studio and browser files are limited to 200 MB, 10 minutes and one or two channels. Export uses 16-bit PCM at the audio context sample rate. Confirm sample rate and alignment before replacing a take.

## First checks

- Start with moderate monitoring volume. Keep the original vocal. Processed sample peaks are limited to 0.94. Bypass and zero Mix preserve the dry level.
- If the meter is blank, start playback on the vocal track, release Hold and check input type. Stereo detection uses the left channel.
- If notes jump, check key, scale, note exclusions and background bleed. Try Wide input and Tracking at 50%. Draw a target for an ambiguous phrase.

### Why is there no Intona.exe in my download?

The **Source code** archives contain the project files. For the standalone app, choose the **Studio** ZIP under Assets, extract everything and open the Intona-Studio folder. The **Web** ZIP opens in a browser. The **VST3** ZIP needs a plugin host.

### Why does my DAW not list Intona?

Check that the scan folder contains `Intona.vst3` with its `Contents` directory intact. Point the host at the parent folder and rescan. Look for **Magnexis** in the effects list. Intona processes an audio track, so it belongs in an effect slot.

### Why does the exported vocal sound doubled?

Solo the new WAV. If it sounds right alone, mute the original track and align the new file with the original start time. If you still hear extra voices, switch off Harmony Player and compare again.

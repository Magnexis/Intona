# Building Intona 0.4.2

Use Visual Studio 2022 C++ Build Tools, CMake 3.25+ and the MIT Steinberg SDK. The SDK license is included. Run in PowerShell.

```powershell
git clone https://github.com/steinbergmedia/vst3sdk.git sdk
git -C sdk checkout 3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96
git -C sdk submodule update --init --recursive
cmake -S . -B build -A x64 -DVSTSDK="$PWD/sdk"
cmake --build build --config Release --target Intona Check HostCheck
ctest --test-dir build -C Release --output-on-failure
```

Find the bundle under build/VST3/Release. For the self-contained HTML use Node 24 and a Windows Emscripten distribution with llvm and emscripten/cache/sysroot folders, tested with Unity 6000.6.5f1 WebGL BuildTools. Run `./BuildWeb.ps1 -Emscripten 'C:\path\to\BuildTools\Emscripten'`. Studio.html is the build template. Open the generated Intona-Studio.html.

## Windows Studio

Use Windows x64 with .NET Framework 4.8, the matching WebView2 runtime and Microsoft.Web.WebView2 SDK version 1.0.3719.77. The desktop shell uses the Framework compiler and embeds the HTML created by BuildWeb.ps1. If the SDK is missing, extract the [official NuGet package](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.3719.77) into a local directory and pass that directory with `-Sdk`. Otherwise the script reads your local NuGet cache.

```powershell
./desktop/Build.ps1
$app = Start-Process ./build/Intona-Studio/Intona.exe -ArgumentList '--self-test' -Wait -PassThru
if ($app.ExitCode) { throw "Desktop smoke test failed" }
```

Keep the DLLs and Microsoft license and notice beside the executable. The self-test runs muted, synthesizes 447 Hz, renders a WAV, checks the corrected frequency and worklet output, and cancels its test download.

## Browser integration

With Chrome and Python Playwright available, run the following from the source directory. The test creates synthetic clips and screenshots in scratch.

```powershell
New-Item -ItemType Directory -Force scratch
node WebCheck.cjs Intona-Studio.html
python BrowserCheck.py Intona-Studio.html scratch
```

HostCheck exercises an in-process test host. It does not certify individual DAWs. For an offline render pass the plug-in DLL, 44.1 kHz mono float32 raw input and a new raw destination as the three arguments to HostCheck.exe.

## Branding assets

The native and WebAssembly editors both render the toolbar from the checked-in `Brand.h`. To update the ribbon and lettering after changing `docs/intona.svg`, run `python BuildBrand.py` with Chrome and Python Playwright installed. Rebuild the VST3, then run BuildWeb.ps1 before building Studio. BuildWeb embeds `docs/mark.svg` and the project license in the HTML. The Windows app and VST3 resource use `desktop/Intona.ico`.

HostCheck can render the actual VST3 editor into a 900 × 536 BGRA buffer. Pass the plug-in DLL followed by `--snapshot` and a new output filename. This test uses an in-memory surface.

## GitHub Pages

GitHub publishes the static site from `main` under `/docs`. Keep `.nojekyll` alongside the site. From the repository root, run `python -m http.server 8765 --bind 127.0.0.1 --directory docs` and visit http://127.0.0.1:8765/. Check the audio switcher, seek position, browser editor and download links before publishing.

For each release, copy the verified Intona-Studio.html from the Web ZIP to `docs/studio.html` unchanged. Update the version, structured data and release URLs in `docs/index.html`. The [sitemap](https://magnexis.github.io/Intona/sitemap.xml) uses case-sensitive project URLs. No separate site build or analytics service is required.

The site samples use 0.35–6.50 seconds of [vocadito_1](../Vocal-tests.md) at 44.1 kHz. Use the original for dry.mp3 and latency-compensated Pop Lead and Hard tune renders for pop.mp3 and hard.mp3. Apply the same 25 ms fade in and 70 ms fade out before encoding mono MP3 at 160 kbps. Retain the recording credits in the footer.

param([Parameter(Mandatory)][string]$Emscripten)
$ErrorActionPreference='Stop'
$sys="$Emscripten\emscripten\cache\sysroot"
$wasm=Join-Path $PSScriptRoot 'core.wasm'
& "$Emscripten\llvm\clang++.exe" --target=wasm32-unknown-emscripten --sysroot="$sys" -isystem "$sys\include\c++\v1" -std=c++17 -fno-exceptions -fno-rtti -O3 -nostdlib '-Wl,--no-entry,--export=__wasm_call_ctors,--export-dynamic,--strip-all' "$PSScriptRoot\Web.cpp" "-L$sys\lib\wasm32-emscripten" -lc -lcompiler_rt -o $wasm
if($LASTEXITCODE){throw 'WebAssembly compilation failed'}
$data=[Convert]::ToBase64String([IO.File]::ReadAllBytes($wasm))
$html=Join-Path $PSScriptRoot 'Intona-Studio.html'
$icon=[Convert]::ToBase64String([IO.File]::ReadAllBytes("$PSScriptRoot\docs\mark.svg"))
$license=Get-Content "$PSScriptRoot\LICENSE" -Raw
(Get-Content "$PSScriptRoot\Studio.html" -Raw -Encoding utf8).Replace('WASM_BASE64',$data).Replace('INTONA_MARK',$icon).Replace('INTONA_LICENSE',$license) | Set-Content $html -Encoding utf8
node "$PSScriptRoot\WebCheck.cjs" $html
if($LASTEXITCODE){throw 'Web tests failed'}

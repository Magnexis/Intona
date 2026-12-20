param(
  [string]$Html = "$PSScriptRoot\..\Intona-Studio.html",
  [string]$Destination = "$PSScriptRoot\..\build\Intona-Studio",
  [string]$Sdk = "$env:USERPROFILE\.nuget\packages\microsoft.web.webview2\1.0.3719.77"
)
$ErrorActionPreference = 'Stop'
$lib = "$Sdk\lib\net462"
$compiler = "$env:windir\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
New-Item -ItemType Directory -Path $Destination -Force | Out-Null
Copy-Item "$lib\Microsoft.Web.WebView2.Core.dll","$lib\Microsoft.Web.WebView2.WinForms.dll","$Sdk\build\native\x64\WebView2Loader.dll" $Destination
Copy-Item "$Sdk\LICENSE.txt" "$Destination\WebView2-LICENSE.txt"
Copy-Item "$Sdk\NOTICE.txt" "$Destination\WebView2-NOTICE.txt"
& $compiler /nologo /optimize+ /platform:x64 /target:winexe "/out:$Destination\Intona.exe" "/win32icon:$PSScriptRoot\Intona.ico" "/resource:$Html,Studio.html" "/reference:$lib\Microsoft.Web.WebView2.Core.dll" "/reference:$lib\Microsoft.Web.WebView2.WinForms.dll" "$PSScriptRoot\Studio.cs"
if ($LASTEXITCODE) { throw 'Intona desktop compilation failed' }

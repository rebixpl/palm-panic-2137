$ErrorActionPreference = 'Stop'
Set-Location "$PSScriptRoot\.."
$dir = 'build\windows'
$out = "$dir\Palm-Panic-2137"
New-Item -ItemType Directory -Force $dir, "$out\assets", "$out\audio" | Out-Null
$header = "$dir\minimp3.h"
if (!(Test-Path $header)) {
    Invoke-WebRequest 'https://raw.githubusercontent.com/lieff/minimp3/eeac2cfdd459f29581132419f870c55cb76c1ddc/minimp3.h' -OutFile $header
}
if ((Get-FileHash $header).Hash -ne '4cad6217a2aacbe0a0b3daef92832dc8b3c9157fead653b22d8e725708fb49a1') {
    throw 'Nieprawidlowa suma kontrolna minimp3.h'
}
$sources = (Get-ChildItem 'src\*.cpp').FullName
& clang-cl.exe /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /D_CRT_SECURE_NO_WARNINGS "/I$dir" $sources windows\main.cpp `
    "/Fe:$out\PalmPanic2137.exe" /link /SUBSYSTEM:WINDOWS /STACK:8388608 /INCREMENTAL:NO user32.lib gdi32.lib `
    shell32.lib ole32.lib uuid.lib d3d11.lib dxgi.lib d3dcompiler.lib windowscodecs.lib xaudio2.lib
if ($LASTEXITCODE) {throw 'Blad kompilacji'}
Copy-Item 'windows\palm.hlsl', 'windows\START.txt' $out -Force
Copy-Item 'assets\*.mesh', 'assets\host.png', 'assets\fox.png', 'assets\mc.png', 'assets\sam.png', 'assets\papa.png' "$out\assets" -Force
Copy-Item '..\audio\*.mp3', 'voices\*.mp3' "$out\audio" -Force
Compress-Archive -Path $out -DestinationPath "$dir\Palm-Panic-2137-Windows-x64.zip" -Force

# .\compilar.ps1  ->  .\build\simple_tts.exe   (gcc do MSYS2)
$ErrorActionPreference = 'Stop'
$aqui = $PSScriptRoot
if (Test-Path "C:\msys64\ucrt64\bin") { $env:PATH = "C:\msys64\ucrt64\bin;$env:PATH" }
New-Item -ItemType Directory -Force "$aqui\build" | Out-Null
gcc -O2 -Wall -I"$aqui\src" "$aqui\src\ptbr_g2p.c" "$aqui\src\ptbr_voz.c" `
    "$aqui\pc\main.c" "$aqui\pc\plataforma.c" -lwinmm -lshell32 -o "$aqui\build\simple_tts.exe"

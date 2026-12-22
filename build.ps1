param([string]$Zig="zig",[string]$Lz4="lz4")
$ErrorActionPreference="Stop"
& $Zig cc -target x86_64-windows-gnu -shared -Os -s -I $Lz4 SkyAI.c "$Lz4/lz4.c" -o SkyAI.dll
if($LASTEXITCODE){throw "Compilation failed"}
Move-Item SkyAI.dll SkyAI.asi -Force

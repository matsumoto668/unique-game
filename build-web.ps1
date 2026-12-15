param([string]$ZigPath = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path build -Force | Out-Null
    python -X utf8 web/pack_assets.py tables
    if ($LASTEXITCODE -ne 0) { throw 'Map data generation failed' }
    & $ZigPath cc -target wasm32-wasi -mexec-model=reactor -std=c11 -Wall -Wextra -Werror -Os '-Wl,--strip-all' -Ibuild game.c web/bridge.c web/world.c -o build/new-moon.wasm
    if ($LASTEXITCODE -ne 0) { throw 'WebAssembly build failed' }
    python -X utf8 web/pack_assets.py bundle
    if ($LASTEXITCODE -ne 0) { throw 'Offline page packaging failed' }
    Write-Output 'play.html'
} finally {
    Pop-Location
}

param([string]$ZigPath = 'zig')
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path build -Force | Out-Null
    & $ZigPath cc -target wasm32-wasi -mexec-model=reactor -std=c11 -Wall -Wextra -Werror -Os '-Wl,--strip-all' game.c web/bridge.c -o build/new-moon.wasm
    if ($LASTEXITCODE -ne 0) { throw 'WebAssembly build failed' }
    $template = Get-Content -LiteralPath web/template.html -Encoding UTF8 -Raw
    $module = [Convert]::ToBase64String([IO.File]::ReadAllBytes((Resolve-Path -LiteralPath build/new-moon.wasm)))
    $template.Replace('__WASM_BASE64__', $module) | Set-Content -LiteralPath play.html -Encoding utf8NoBOM -NoNewline
    Write-Output 'play.html'
} finally {
    Pop-Location
}

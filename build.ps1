param(
    [string]$ZigPath = 'zig',
    [switch]$Test
)

$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    New-Item -ItemType Directory -Path build -Force | Out-Null
    $warnings = @('-std=c11', '-Wall', '-Wextra', '-Werror')
    foreach ($source in @('game', 'main', 'view')) {
        & $ZigPath cc @warnings -O2 -c "$source.c" -o "build/$source.o"
        if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $source.c" }
    }
    & $ZigPath cc -municode -mwindows build/main.o build/view.o build/game.o -lgdi32 -luser32 -limm32 -o build/NewMoonDiary.exe
    if ($LASTEXITCODE -ne 0) { throw 'Game link failed' }
    if ($Test) {
        & $ZigPath cc @warnings -O2 -I. tests/week.c build/game.o -o build/week-test.exe
        if ($LASTEXITCODE -ne 0) { throw 'Test build failed' }
        & ./build/week-test.exe
        if ($LASTEXITCODE -ne 0) { throw 'First-week tests failed' }
    }
    Write-Output 'build/NewMoonDiary.exe'
} finally {
    Pop-Location
}

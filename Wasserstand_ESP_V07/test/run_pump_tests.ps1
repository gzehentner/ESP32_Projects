$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = Join-Path ([IO.Path]::GetTempPath()) ("pump-tests-" + [guid]::NewGuid() + ".exe")
    $failed = $false
    foreach ($live in 0, 1) {
        & g++ -std=c++11 -Wall -Wextra -Wno-unused-parameter -Itest/host -Iinclude -DARDUINO_ARCH_ESP32 -DESP32=1 -DMyBoardIsDevC=1 -DMyUSE_ADC=1 "-DisLiveSystem=$live" test/test_pumpControl.cpp src/pumpControl.cpp src/EvaluateSensor.cpp -o $out
        if ($LASTEXITCODE -ne 0) { throw "Build fehlgeschlagen (isLiveSystem=$live)" }
        & $out
        if ($LASTEXITCODE -ne 0) { $failed = $true }
    }
    if ($failed) { throw 'Pumpentests fehlgeschlagen' }
} finally {
    Pop-Location
    if ($out -and (Test-Path -LiteralPath $out)) { Remove-Item -LiteralPath $out }
}

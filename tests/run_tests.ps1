$ErrorActionPreference = "Stop"

g++ -std=c++17 -Wall -Wextra -Iinclude src/main.cpp -o aether.exe

$outHello = .\aether.exe .\examples\hello.ae
if (($outHello | Out-String).Trim() -ne "50") {
    throw "hello.ae failed: got '$outHello'"
}

$tmpBad = Join-Path $env:TEMP "aether_bad_dim.ae"
"let bad = 10 m + 2 s;" | Set-Content -Path $tmpBad -NoNewline

$prevErr = $ErrorActionPreference
$ErrorActionPreference = "Continue"
$badOut = .\aether.exe $tmpBad 2>&1
$exitCode = $LASTEXITCODE
$ErrorActionPreference = $prevErr

Remove-Item $tmpBad -Force

if ($exitCode -eq 0) {
    throw "bad_dim test should have failed with DimensionError"
}
if (($badOut | Out-String) -notmatch "DimensionError") {
    throw "expected DimensionError diagnostic, got: $badOut"
}

Write-Host "ALL TESTS PASSED"
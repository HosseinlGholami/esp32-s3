# Activate ESP-IDF in this PowerShell session only.
$env:PYTHONUTF8 = '1'
$env:IDF_TOOLS_PATH = Join-Path $HOME '.espressif'
$exportScript = Join-Path $env:IDF_TOOLS_PATH 'esp-idf-v6.1.1\export.ps1'
if (-not (Test-Path -LiteralPath $exportScript)) {
    throw "ESP-IDF v6.1.1 was not found at $exportScript. See the system requirements README."
}
. $exportScript

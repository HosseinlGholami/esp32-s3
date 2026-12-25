$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    if (!(Test-Path .venv/Scripts/python.exe)) {
        python -m venv .venv
        if ($LASTEXITCODE) { throw 'Python environment setup failed' }
    }
    & .venv/Scripts/python.exe -m pip install --disable-pip-version-check -r requirements.txt
    if ($LASTEXITCODE) { throw 'Dependency installation failed' }
    & .venv/Scripts/python.exe app.py --open
} finally {
    Pop-Location
}

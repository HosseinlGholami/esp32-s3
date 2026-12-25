$ErrorActionPreference = 'Stop'
$param = Resolve-Path "$PSScriptRoot/../../components/service/param"
$exe = Join-Path $env:TEMP 'es3c28p-param-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$param" "-I$param/include" "$PSScriptRoot/test.c" -o $exe
if ($LASTEXITCODE) { throw 'Parameter test compilation failed' }
& $exe
if ($LASTEXITCODE) { throw 'Parameter tests failed' }

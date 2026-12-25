$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot/../.."
$diag = "$root/components/service/diagnostics"
$front = "$root/components/logic/front-user"
$core = "$root/components/logic/core-fsm"
$param = "$root/components/service/param"
$ui = "$root/components/service/ui"
$includes = 'base/board_hw','base/lcd','base/mic','base/speaker','base/touch','base/nvs_store','service/board','service/diagnostics','service/param','service/ui','logic/core-fsm','logic/front-user' | ForEach-Object { "-I$root/components/$_/include" }
$exe = Join-Path $env:TEMP 'es3c28p-m1-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$diag" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$ui/interaction.c" "$ui/ui.c" "$front/front_user.c" "$core/core_fsm.c" "$core/settings.c" `
    "$param/param.c" "$param/param_diag.c" "$PSScriptRoot/test.c" -o $exe
if ($LASTEXITCODE) { throw 'Test compilation failed' }
& $exe @args
if ($LASTEXITCODE) { throw 'Diagnostic checks failed' }
$nav = Join-Path $env:TEMP 'es3c28p-navigation-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$ui" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$ui/designed_ui.c" "$front/designer_front.c" "$core/core_fsm.c" "$core/settings.c" `
    "$param/param.c" "$param/param_diag.c" "$PSScriptRoot/navigation_test.c" -o $nav
if ($LASTEXITCODE) { throw 'Navigation test compilation failed' }
& $nav
if ($LASTEXITCODE) { throw 'Navigation tests failed' }
$audio = Join-Path $env:TEMP 'es3c28p-m1-audio-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$diag" @includes "$PSScriptRoot/audio_test.c" -o $audio
if ($LASTEXITCODE) { throw 'Audio test compilation failed' }
& $audio
if ($LASTEXITCODE) { throw 'Audio tests failed' }
Write-Output 'PASS: capture, one-time playback, expiry, cancellation and RX failure'

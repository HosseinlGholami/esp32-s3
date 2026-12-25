$ErrorActionPreference = 'Stop'
$root = Resolve-Path "$PSScriptRoot/../.."
$diag = "$root/components/service/diagnostics"
$front = "$root/components/logic/front-user"
$core = "$root/components/logic/core-fsm"
$param = "$root/components/service/param"
$ui = "$root/components/service/ui"
$includes = 'base/board_hw','base/lcd','base/mic','base/speaker','base/touch','base/nvs_store','service/board','service/diagnostics','service/param','service/ui','service/wifi','service/market','logic/core-fsm','logic/front-user' | ForEach-Object { "-I$root/components/$_/include" }
$fakes = "$PSScriptRoot/wifi_service_fake.c", "$PSScriptRoot/market_service_fake.c"
$exe = Join-Path $env:TEMP 'es3c28p-m1-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$diag" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$ui/interaction.c" "$ui/ui.c" "$front/front_user.c" "$core/core_fsm.c" "$core/settings.c" "$core/wifi_draft.c" "$core/ota_draft.c" `
    "$param/param.c" "$param/param_diag.c" @fakes "$PSScriptRoot/test.c" -o $exe
if ($LASTEXITCODE) { throw 'Test compilation failed' }
& $exe @args
if ($LASTEXITCODE) { throw 'Diagnostic checks failed' }
$nav = Join-Path $env:TEMP 'es3c28p-navigation-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$ui" "-I$core" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$ui/designed_ui.c" "$front/designer_front.c" "$core/core_fsm.c" "$core/settings.c" "$core/wifi_draft.c" "$core/ota_draft.c" `
    "$param/param.c" "$param/param_diag.c" @fakes "$PSScriptRoot/navigation_test.c" -o $nav
if ($LASTEXITCODE) { throw 'Navigation test compilation failed' }
& $nav
if ($LASTEXITCODE) { throw 'Navigation tests failed' }
$serviceTest = Join-Path $env:TEMP 'es3c28p-wifi-service.exe'
$wifiDir = "$root/components/service/wifi"
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$wifiDir" @includes `
    "$wifiDir/wifi_service.c" "$PSScriptRoot/wifi_service_test.c" -o $serviceTest
if ($LASTEXITCODE) { throw 'Wi-Fi service test compilation failed' }
& $serviceTest
if ($LASTEXITCODE) { throw 'Wi-Fi service tests failed' }
$wifi = Join-Path $env:TEMP 'es3c28p-wifi-draft-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$diag" "-I$core" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$core/core_fsm.c" "$core/settings.c" "$core/wifi_draft.c" "$core/ota_draft.c" `
    "$param/param.c" "$param/param_diag.c" @fakes "$PSScriptRoot/wifi_draft_test.c" -o $wifi
if ($LASTEXITCODE) { throw 'Wi-Fi draft test compilation failed' }
& $wifi
if ($LASTEXITCODE) { throw 'Wi-Fi draft tests failed' }
$generated = "$root/components/service/ui/generated"
$settings = Join-Path $env:TEMP 'es3c28p-wifi-settings-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$ui" "-I$core" @includes "-I$param" "-I$PSScriptRoot/../param" `
    "$ui/designed_ui.c" "$generated/layout.c" "$front/designer_front.c" "$core/core_fsm.c" "$core/settings.c" "$core/wifi_draft.c" "$core/ota_draft.c" `
    "$param/param.c" "$param/param_diag.c" @fakes "$PSScriptRoot/wifi_settings_test.c" -o $settings
if ($LASTEXITCODE) { throw 'Wi-Fi settings test compilation failed' }
& $settings
if ($LASTEXITCODE) { throw 'Wi-Fi settings tests failed' }
$market = "$root/components/service/market"
$marketexe = Join-Path $env:TEMP 'es3c28p-market-parse-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$market/include" "-I$market" `
    "$market/market_parse.c" "$PSScriptRoot/market_parse_test.c" -o $marketexe
if ($LASTEXITCODE) { throw 'Market parse test compilation failed' }
& $marketexe
if ($LASTEXITCODE) { throw 'Market parse tests failed' }
$audio = Join-Path $env:TEMP 'es3c28p-m1-audio-test.exe'
gcc -std=gnu11 -Wall -Wextra -Werror "-I$PSScriptRoot" "-I$diag" @includes "$PSScriptRoot/audio_test.c" -o $audio
if ($LASTEXITCODE) { throw 'Audio test compilation failed' }
& $audio
if ($LASTEXITCODE) { throw 'Audio tests failed' }
Write-Output 'PASS: capture, one-time playback, expiry, cancellation and RX failure'

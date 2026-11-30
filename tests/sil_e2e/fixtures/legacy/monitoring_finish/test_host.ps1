$ErrorActionPreference = 'Stop'
$prod = $env:DOMAIN_PROJECT_ROOT
$stage = $PSScriptRoot
$fixture = Join-Path $env:SIL_FIXTURE_ROOT 'DOMAIN/tests/host'
$sources = @("$stage\test_monitoring_dispatch.c",
    "$prod\src\interface\domain_interface_core.c",
    "$stage\network\board\s32k344_domain\net_domain_board.c",
    "$prod\network\src\platform\net_boot_id.c")
$sources += @(Get-ChildItem "$prod\src\application" -Filter *.c |
    Where-Object { $_.Name -ne 'domain_application_entry.c' } |
    ForEach-Object { $_.FullName })
foreach ($file in (Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.c)) {
    $candidate = Join-Path $stage $file.FullName.Substring($prod.Length + 1)
    if (Test-Path $candidate) { $sources += $candidate }
    else { $sources += $file.FullName }
}
$esp = $env:ESP32_PROJECT_ROOT
$sources += @("$esp\components\uart\uart_m_codec.c",
    "$esp\components\uart\uart_m_frame.c", "$esp\components\uart\uart_m_crc16.c")
$includes = @("-I$stage\src\application", "-I$stage\src\interface", "-I$prod\src\application",
    "-I$prod\src\interface", "-I$prod\network\include", "-I$fixture",
    "-I$esp\components\uart\include", "-I$prod\src\board",
    "-I$stage\network\src\l02_typed_handoff\m03_typed_handoff",
    "-I$prod\network\board\s32k344_domain")
$headerDirs = Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.h |
    ForEach-Object { $_.DirectoryName } | Sort-Object -Unique
foreach ($dir in $headerDirs) { $includes += "-I$dir" }
& $env:GCC_PATH -std=c99 -Wall -Wextra -Wpedantic -Werror `
    -DNETWORK_UPPER_NODE_PROFILE=5 -DNET_BOARD_DOMAIN_C2_HOOK=NetDomainBoard_C2Config `
    @includes @sources -o "$stage\test_monitoring_dispatch.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
foreach ($case in @('dispatch_normal', 'dispatch_same_step', 'dispatch_state_same_step', 'dispatch_borrowed',
    'dispatch_expired', 'dispatch_alive', 'query_plan')) {
    & "$stage\test_monitoring_dispatch.exe" $case
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

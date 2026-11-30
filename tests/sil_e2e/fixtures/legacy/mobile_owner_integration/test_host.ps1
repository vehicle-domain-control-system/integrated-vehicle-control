$ErrorActionPreference = 'Stop'
$prod = $env:DOMAIN_PROJECT_ROOT
$stage = $PSScriptRoot
$fixture = Join-Path $env:SIL_FIXTURE_ROOT 'DOMAIN/tests/host'
$sources = @("$stage\test_mobile_context_owner.c",
    "$stage\src\application\domain_network_admission_bridge_private.c",
    "$prod\src\application\domain_request_coordinator.c",
    "$prod\src\application\request_manager.c",
    "$prod\src\application\command_manager.c",
    "$prod\src\application\result_manager.c",
    "$prod\src\interface\domain_interface_core.c")
$sources += @(Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.c |
    Where-Object { $_.Name -ne 'net_domain_owner_binding.c' } |
    ForEach-Object { $_.FullName })
$esp = $env:ESP32_PROJECT_ROOT
$sources += @("$esp\components\uart\uart_m_codec.c",
    "$esp\components\uart\uart_m_frame.c", "$esp\components\uart\uart_m_crc16.c")
$includes = @("-I$stage\src\application", "-I$prod\src\application",
    "-I$prod\src\interface", "-I$prod\network\include", "-I$fixture",
    "-I$esp\components\uart\include")
$headerDirs = Get-ChildItem "$prod\network\src\l0*" -Recurse -Filter *.h |
    ForEach-Object { $_.DirectoryName } | Sort-Object -Unique
foreach ($dir in $headerDirs) { $includes += "-I$dir" }
& $env:GCC_PATH -std=c99 -Wall -Wextra -Wpedantic -Werror `
    -DNETWORK_UPPER_NODE_PROFILE=5 @includes @sources `
    -o "$stage\test_mobile_context_owner.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
foreach ($case in @('copy', 'p6_absent', 'valid_copy', 'context_mismatch',
    'context_change', 'lifecycle_invalidation', 'timestamp_expiry', 'capacity_replay_rollover')) {
    & "$stage\test_mobile_context_owner.exe" $case
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

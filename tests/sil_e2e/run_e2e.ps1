param([switch]$SkipBuild, [switch]$SkipAndroid)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$artifacts = Join-Path $root '_build/additional_e2e'
# Path-only archival adaptation. REPRODUCTION_NOT_RUN; see README.md.
$cmake = $env:CMAKE_PATH
$mobile = $env:ANDROID_PROJECT_ROOT
$buildRoot = $env:SIL_BUILD_ROOT
$gcc = $env:GCC_PATH
$make = $env:MAKE_PATH
if (-not $buildRoot) { throw 'Set SIL_BUILD_ROOT to a short writable build directory' }
if (-not $SkipBuild -and (-not $cmake -or -not $gcc -or -not $make)) {
    throw 'Set CMAKE_PATH, GCC_PATH and MAKE_PATH'
}
if (-not $SkipAndroid -and -not $mobile) { throw 'Set ANDROID_PROJECT_ROOT' }
if (-not $env:CIS_PROJECT_ROOT) { $env:CIS_PROJECT_ROOT = Join-Path $artifacts 'cis/firmware/CIS' }
New-Item -ItemType Directory -Path $artifacts -Force | Out-Null
function Invoke-SilNative([string]$Exe, [string[]]$Arguments, [string]$Log) {
    & $Exe @Arguments 2>&1 | Tee-Object -FilePath $Log | Out-Null
    if ($LASTEXITCODE -ne 0) {
        Get-Content -LiteralPath $Log -Tail 30
        throw "SIL command failed: $Exe ($LASTEXITCODE)"
    }
}
Push-Location $root
try {
    if (-not (Test-Path "$env:CIS_PROJECT_ROOT/src/cis_app.c")) {
        $repo = $env:TEAM_REPO_ROOT
        if (-not $repo) { throw 'Set TEAM_REPO_ROOT or restore CIS_PROJECT_ROOT first' }
        if ($env:CIS_PROJECT_ROOT -ne (Join-Path $artifacts 'cis/firmware/CIS')) {
            throw 'Restore the configured CIS_PROJECT_ROOT before running'
        }
        New-Item -ItemType Directory -Path "$artifacts/cis" -Force | Out-Null
        & git -c "safe.directory=$repo" -C $repo archive --format=tar "--output=$artifacts/cis.tar" 74e2abdda3c0dcf8ac2fe6f7d1dfd4a693ccaf55 firmware/CIS/src firmware/CIS/NETWORK_INTEGRATION.md
        if ($LASTEXITCODE -ne 0) { throw 'CIS minimal archive failed' }
        & tar -xf "$artifacts/cis.tar" -C "$artifacts/cis"
        if ($LASTEXITCODE -ne 0) { throw 'CIS archive extraction failed' }
    }
    if (-not $SkipBuild) {
        foreach ($stage in @('CIS','DOMAIN','VSS')) {
            $build = Join-Path $buildRoot "additional_e2e_$($stage.ToLowerInvariant())"
            $target = if ($stage -eq 'DOMAIN') { 'domain_esp_stage' } else { "$($stage.ToLowerInvariant())_stage" }
            Invoke-SilNative $cmake @('-S', $PSScriptRoot, '-B', $build, '-G', 'MinGW Makefiles', "-DCMAKE_C_COMPILER=$gcc", "-DCMAKE_MAKE_PROGRAM=$make", "-DSTAGE=$stage") "$artifacts/configure_$stage.log"
            Invoke-SilNative $cmake @('--build',$build,'--target',$target,'--parallel','4') "$artifacts/build_$stage.log"
        }
    }
    Invoke-SilNative (Join-Path $buildRoot 'additional_e2e_cis/cis_stage.exe') @("$artifacts/cis_can.txt") "$artifacts/cis.log"
    $domain = Join-Path $buildRoot 'additional_e2e_domain/domain_esp_stage.exe'
    Invoke-SilNative $domain @("$artifacts/cis_can.txt","$artifacts/domain_warning_can.txt","$artifacts/cis_uart.txt","$artifacts/cis_ble.txt","$artifacts/context_cis.txt",'ALL') "$artifacts/domain_cis.log"
    Invoke-SilNative (Join-Path $buildRoot 'additional_e2e_vss/vss_stage.exe') @("$artifacts/domain_warning_can.txt","$artifacts/vss_status_can.txt") "$artifacts/vss.log"
    foreach ($case in @('normal','caution','emergency','downgrade','clear','no_object','invalid','no_echo','recover','restored','initial_no_data')) {
        Invoke-SilNative $domain @("$artifacts/cis_can.txt","$artifacts/${case}_warning.txt","$artifacts/${case}_uart.txt","$artifacts/${case}_ble.txt","$artifacts/${case}_context.txt",$case) "$artifacts/${case}_domain.log"
    }
    Invoke-SilNative $domain @("$artifacts/vss_status_can.txt","$artifacts/vss_warning.txt","$artifacts/vss_uart.txt","$artifacts/vss_ble.txt","$artifacts/context_vss.txt",'VSS') "$artifacts/domain_vss.log"
    if (-not $SkipAndroid) {
        $backup = "$artifacts/prior_android_results"
        if (-not (Test-Path $backup)) {
            New-Item -ItemType Directory -Path $backup | Out-Null
            Copy-Item "$mobile/app/build/test-results/testDebugUnitTest/TEST-*.xml" $backup
        }
        Push-Location $mobile
        try {
            Invoke-SilNative "$mobile/gradlew.bat" @('testDebugUnitTest','--offline','--no-daemon','--console=plain','--init-script',"$PSScriptRoot/android.init.gradle","-PsilRoot=$root",'--tests','com.vdcs.mobile.data.AdditionalSilPayloadTest') "$artifacts/android_gradle.log"
            Copy-Item "$mobile/app/build/test-results/testDebugUnitTest/TEST-com.vdcs.mobile.data.AdditionalSilPayloadTest.xml" "$artifacts/android_junit.xml"
        } finally { Pop-Location }
    }
    $hashes = @(Get-ChildItem $artifacts -File -Filter '*.txt' | ForEach-Object {
        @{file=$_.Name;bytes=$_.Length;sha256=(Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash}
    })
    @{scenario='additional ECU E2E';clock='producer clock retained; Domain=producer+210ms; isolated mobile case subtracts its first producer timestamp';artifacts=$hashes} |
        ConvertTo-Json -Depth 5 | Set-Content -LiteralPath "$artifacts/artifact_manifest.json" -Encoding UTF8
    Get-Content "$artifacts/cis.log"
    Get-Content "$artifacts/vss.log" -Tail 3
    Get-Content "$artifacts/domain_vss.log" -Tail 2
    if (-not $SkipAndroid) { Get-Content "$artifacts/android_projection.log" -Tail 1 }
} finally { Pop-Location }

# Run on Windows x64 with VS 2022 C++ tools, CMake >= 3.21, and (unless -NativeOnly)
# a licensed Unity Editor with Windows standalone Mono build support. No production
# Unity project is modified; a disposable project and independent evidence are created.
[CmdletBinding()]
param(
    [string]$UnityEditor,
    [switch]$NativeOnly,
    [switch]$VerifyInputsOnly,
    [ValidateRange(1,32)][int]$Jobs = 2,
    [ValidateRange(1,32)][int]$TestJobs = 1,
    [ValidateRange(60,86400)][int]$UnityTimeoutSeconds = 7200,
    [string]$EvidenceRoot = (Join-Path $PSScriptRoot 'qualification-win-2h')
)
$ErrorActionPreference = 'Stop'
$root = [System.IO.Path]::GetFullPath($PSScriptRoot)
if ($env:OS -ne 'Windows_NT' -or -not [Environment]::Is64BitProcess) { throw 'Run this script in 64-bit Windows PowerShell or pwsh.' }
if (-not $NativeOnly -and -not $VerifyInputsOnly) {
    if ([string]::IsNullOrWhiteSpace($UnityEditor)) { throw 'Supply -UnityEditor with the exact licensed Unity.exe path, or explicitly use -NativeOnly.' }
    $UnityEditor = (Resolve-Path -LiteralPath $UnityEditor).Path
    if (-not (Test-Path -LiteralPath $UnityEditor -PathType Leaf)) { throw 'Unity executable not found.' }
}
$EvidenceRoot = [System.IO.Path]::GetFullPath($EvidenceRoot)
$run = Join-Path $EvidenceRoot ((Get-Date).ToString('yyyyMMdd-HHmmss-fff') + '-' + [Guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $run | Out-Null
$build = Join-Path $run 'native-build'
$statePath = Join-Path $run 'qualification-status.json'
$state = [ordered]@{ version='0.35.8d.4d.2h.46'; portabilityTestBlob='8ce50e7bf4fd522239dd1a474387adddd96baa66'; candidateEngineBlob='d9aecc69610db6174e11e591c25c4ef788236d3e'; baselineCommit='0a9421751171cb607ee1e5a223604b0c4c5510c4'; checkoutCommit=$null; feature=225; abi=1; status='IN_PROGRESS'; nativeBuild='NOT_RUN'; ctest='NOT_RUN'; nativeAbiAndReplay='NOT_RUN'; foundationRecovery='NOT_RUN'; unityPlayerBuild='NOT_RUN'; unityPlayerRuntime='NOT_RUN'; memorySmoke='NOT_RUN'; managed2h='NOT_RUN'; boundaryExport='NOT_RUN'; sourceSha256=$null; dllSha256=$null; playerDllSha256=$null; failure=$null; evidence=$run; frozenInputsBefore='NOT_RUN'; frozenInputsAfter='NOT_RUN'; manifestSha256=$null; registrySha256=$null; nativeOnly=[bool]$NativeOnly; verifyInputsOnly=[bool]$VerifyInputsOnly; jobs=$Jobs; testJobs=$TestJobs }
$registryPath = Join-Path $root 'validation/stage471/registry.json'
$receipts = New-Object System.Collections.ArrayList
$script:inputHashes = $null
function Verify-FrozenInputs {
    # Bind evidence to the exact accepted production revision, not the old
    # v4.66 freeze. Allow documentation/CI-only descendants, but no changes
    # to the native, managed or retained fixture inputs.
    $base = $state.baselineCommit
    $paths = @('src','include','tests','CMakeLists.txt','Unity','validation/platform','validation/stage373/foundation-rescue-experiment.cpp','validation/stage471/registry.json')
    $extra = @('Qualify-WindowsUnity-2h.ps1','validation/stage571/qualification.cpp','validation/stage572/Fortress2hSmoke.cs')
    $baseProbeInputs = @(& git -C $root ls-tree -r --name-only $base -- validation | Where-Object { $_ -match '\.(cpp|h|hpp|py)
    $head = (& git -C $root rev-parse HEAD)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot identify checkout commit.' }
    $state.checkoutCommit = [string]$head
    & git -C $root merge-base --is-ancestor $base HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Accepted production revision is not an ancestor of checkout.' }
    # Permit only exact candidate engine and test blobs; historical baseline remains unchanged.
    & git -C $root diff --quiet $base HEAD -- @paths ':(exclude)tests/physical_bridge_atomic.cpp' ':(exclude)src/engine.cpp'
    if ($LASTEXITCODE -ne 0) { throw 'Accepted production or managed input differs.' }
    # Enumerate exact fixture triples from the accepted tree; compare the
    # complete tracked inventory as well as file content before/after.
    $baseFixtures = @(& git -C $root ls-tree -r --name-only $base -- validation | Where-Object { $_ -match '\.(initial|journal|expected)$' })
    if ($LASTEXITCODE -ne 0 -or @($baseFixtures | Where-Object { $_ -match '\.initial$' }).Count -ne 433 -or $baseFixtures.Count -ne 1299) { throw 'Accepted fixture inventory mismatch.' }
    $currentFixtures = @(Get-ChildItem -LiteralPath (Join-Path $root 'validation') -Recurse -File | Where-Object { $_.Extension -cin @('.initial','.journal','.expected') } | ForEach-Object { $_.FullName.Substring($root.TrimEnd('\','/').Length+1).Replace('\','/') })
    if (@(Compare-Object ($baseFixtures | Sort-Object) ($currentFixtures | Sort-Object) -CaseSensitive).Count) { throw 'Fixture inventory differs.' }
    $tracked = @(& git -C $root ls-tree -r --name-only $base -- @paths)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot enumerate production inputs.' }
    $all = @($tracked + $baseFixtures + $baseProbeInputs + $extra | Sort-Object -Unique)
    $hashes = [ordered]@{}
    foreach ($name in $all) {
        $file = Join-Path $root $name
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing input: $name" }
        # Git filters normalize checkout CRLF for comparison to the exact blob.
        $blob = (& git -C $root hash-object "--path=$name" -- $file)
        if ($LASTEXITCODE -ne 0) { throw "Cannot hash input: $name" }
        if ($name -ceq 'src/engine.cpp') {
            $expected = $state.candidateEngineBlob
            $headBlob = (& git -C $root rev-parse "HEAD:$name")
            if ($LASTEXITCODE -ne 0 -or $headBlob -ne $expected) { throw 'Candidate engine blob differs.' }
        } elseif ($name -ceq 'tests/physical_bridge_atomic.cpp') {
            $expected = $state.portabilityTestBlob
            $headBlob = (& git -C $root rev-parse "HEAD:$name")
            if ($LASTEXITCODE -ne 0 -or $headBlob -ne $expected) { throw 'Portability test blob differs from exact candidate.' }
        } elseif ($extra -ccontains $name) { $expected = (& git -C $root rev-parse "HEAD:$name") } else { $expected = (& git -C $root rev-parse "${base}:$name") }
        if ($LASTEXITCODE -ne 0 -or $blob -ne $expected) { throw "Input differs: $name" }
        $hashes[$name] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    $serialized = ConvertTo-Json -InputObject $hashes -Depth 3 -Compress
    if ($null -eq $script:inputHashes) {
        $script:inputHashes = $serialized
        $serialized | Set-Content -LiteralPath (Join-Path $run 'current-input-sha256.json') -Encoding UTF8
    } elseif ($serialized -cne $script:inputHashes) { throw 'Input bytes changed during qualification.' }
    $state.manifestSha256 = (Get-FileHash -LiteralPath (Join-Path $run 'current-input-sha256.json') -Algorithm SHA256).Hash.ToLowerInvariant()
    $state.registrySha256 = (Get-FileHash -LiteralPath $registryPath -Algorithm SHA256).Hash.ToLowerInvariant()
}
function Add-Receipt { param([string]$Log,[int]$Code)
    [void]$receipts.Add([ordered]@{log=(Split-Path -Leaf $Log); exitCode=$Code})
    ConvertTo-Json -InputObject @($receipts.ToArray()) -Depth 4 | Set-Content -LiteralPath (Join-Path $run 'process-exits.json') -Encoding UTF8
}
function Write-EvidenceBundle {
    # Only small qualification artifacts; never package the build tree, Unity cache or player.
    $names = @('qualification-status.json','current-input-sha256.json','process-exits.json','cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log','build.log','native-ctest.xml','native-ctest.log','native-consumer.log','foundation-acceptance.log','unity-create.log','unity-build.log','unity-build-pass.txt','unity-runtime.log','unity-runtime-pass.txt','boundary-build.log','boundary-export.log','boundary-fixtures-sha256.json','strength.initial','strength.before','strength.after','strength.expected','strength.journal','demolition.initial','demolition.before','demolition.after','demolition.expected','demolition.journal')
    $files = @(); $hashes = [ordered]@{}
    foreach ($name in $names) {
        $file = Join-Path $run $name
        if (Test-Path -LiteralPath $file -PathType Leaf) { $files += $file; $hashes[$name]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() }
    }
    $index = Join-Path $run 'evidence-sha256.json'
    [ordered]@{version=$state.version; files=$hashes} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $index -Encoding UTF8
    $files += $index
    $bundle = Join-Path $run 'platform-evidence.zip'
    Compress-Archive -LiteralPath $files -DestinationPath $bundle -Force
    Write-Host "Return this evidence bundle: $bundle"
}
function Write-State { $state | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $statePath -Encoding UTF8 }
function Invoke-Logged {
    param([string]$Exe,[string[]]$Arguments,[string]$Log)
    Write-Host "Running $Exe -> $Log"
    # Use the call operator with array arguments; logs from both streams are preserved.
    # Windows PowerShell 5 treats redirected native stderr as ErrorRecord, so scope Continue
    # here and rely on the actual native exit code (not stderr warnings) for success.
    $saved = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $Exe @Arguments 2>&1 | Tee-Object -FilePath $Log
        $code = $LASTEXITCODE
    } finally { $ErrorActionPreference = $saved }
    Add-Receipt $Log $code
    if ($code -ne 0) { throw "$Exe failed with exit $code; see $Log" }
}
function Invoke-UnityProcess {
    param([string]$Exe,[string[]]$Arguments,[string]$Log)
    # All values are discrete Windows argv elements. Reject embedded quotes; the
    # Windows file paths used here never need them. Escape trailing backslashes.
    $quoted = foreach ($arg in $Arguments) {
        if ($arg.Contains('"')) { throw 'Embedded double quote in Unity argument.' }
        '"' + ($arg -replace '(\\+)$','$1$1') + '"'
    }
    Write-Host "Running $Exe -> $Log"
    $p = Start-Process -FilePath $Exe -ArgumentList ($quoted -join ' ') -PassThru
    try {
        if (-not $p.WaitForExit($UnityTimeoutSeconds * 1000)) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            throw "Unity process deadline exceeded; see $Log"
        }
        Add-Receipt $Log $p.ExitCode
        if ($p.ExitCode -ne 0) { throw "Unity exited $($p.ExitCode); see $Log" }
    } finally { $p.Dispose() }
}
function Require-LogText { param([string]$File,[string]$Text) if (-not (Test-Path -LiteralPath $File) -or -not (Select-String -LiteralPath $File -SimpleMatch $Text -Quiet)) { throw "Required evidence absent: $Text in $File" } }
Write-State
try {
    if ($VerifyInputsOnly) {
        $state.sourceSha256 = (Get-FileHash -LiteralPath (Join-Path $root 'src/engine.cpp') -Algorithm SHA256).Hash.ToLowerInvariant()
        Verify-FrozenInputs
        $state.frozenInputsBefore='PASS'
        Verify-FrozenInputs
        $state.frozenInputsAfter='PASS'
        $state.status='INPUTS_VERIFIED_UNITY_NOT_RUN'; Write-State
        Write-Host "PASS current Unity qualification input verification: $run"
        return
    }
    $cmake = (Get-Command cmake -CommandType Application | Select-Object -First 1).Source
    $ctest = (Get-Command ctest -CommandType Application | Select-Object -First 1).Source
    $state.sourceSha256 = (Get-FileHash -LiteralPath (Join-Path $root 'src/engine.cpp') -Algorithm SHA256).Hash.ToLowerInvariant()
    Verify-FrozenInputs
    $state.frozenInputsBefore='PASS'; Write-State
    $state.nativeBuild='RUNNING'; Write-State
    Invoke-Logged $cmake @('--version') (Join-Path $run 'cmake-version.log')
    Invoke-Logged $cmake @('-S',$root,'-B',$build,'-G','Visual Studio 17 2022','-A','x64','-DBUILD_TESTING=ON','-DFE_PLATFORM_QUALIFICATION=ON','-DCMAKE_CXX_FLAGS_RELEASE=/O1 /DNDEBUG /MD /bigobj') (Join-Path $run 'configure.log')
    # Fail early on shared engine/linkage errors before building every direct-source test.
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--target','FortressEngine','fortress_platform_probe','--parallel',[string]$Jobs) (Join-Path $run 'native-preflight-build.log')
    # The six original MSVC string-header failures are covered explicitly.
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--target','structural_scalable_workshop_tests','structural_construction_scheduling_tests','structural_rescue_ablation_tests','structural_rescue_adaptive_tests','structural_rescue_capacity_tests','structural_rescue_deadline_tests','--parallel',[string]$Jobs) (Join-Path $run 'portability-preflight-build.log')
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--parallel',[string]$Jobs) (Join-Path $run 'build.log')
    $dll = Join-Path $build 'Release/FortressEngine.dll'
    $probe = Join-Path $build 'Release/fortress_platform_probe.exe'
    if (-not (Test-Path -LiteralPath $dll) -or -not (Test-Path -LiteralPath $probe)) { throw 'Native DLL or public ABI probe missing.' }
    $state.dllSha256 = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
    $state.nativeBuild='PASS'; Write-State
    $state.ctest='RUNNING'; Write-State
    $junit = Join-Path $run 'native-ctest.xml'
    Invoke-Logged $ctest @('--test-dir',$build,'-C','Release','--output-on-failure','--no-tests=error','--timeout','900','-j',[string]$TestJobs,'--output-junit',$junit) (Join-Path $run 'native-ctest.log')
    [xml]$results = Get-Content -LiteralPath $junit -Raw
    $cases = @($results.SelectNodes('//testcase'))
    if ($cases.Count -ne 589 -or @($cases | Where-Object { $_.status -ne 'run' }).Count -ne 0 -or @($cases | ForEach-Object { $_.name } | Sort-Object -Unique).Count -ne 589 -or @($results.SelectNodes('//testcase/failure | //testcase/error | //testcase/skipped')).Count -ne 0) { throw 'The complete 589-case native CTest gate did not pass.' }
    $registry = Get-Content -LiteralPath $registryPath -Raw | ConvertFrom-Json
    $expectedTests = @($registry.PSObject.Properties | ForEach-Object { foreach ($test in $_.Value) { [string]$test } } | Sort-Object)
    $actualTests = @($cases | ForEach-Object { [string]$_.name } | Sort-Object)
    if ($expectedTests.Count -ne 589 -or @(Compare-Object -ReferenceObject $expectedTests -DifferenceObject $actualTests -CaseSensitive).Count -ne 0) { throw 'CTest names differ from the frozen 589-test inventory.' }
    $state.ctest='PASS'; Write-State
    $state.nativeAbiAndReplay='RUNNING'; Write-State
    $nativeLog = Join-Path $run 'native-consumer.log'
    Invoke-Logged $probe @('--fixtures',(Join-Path $root 'validation')) $nativeLog
    Require-LogText $nativeLog 'ALL_NATIVE_EXPORTS_PASS 292'
    Require-LogText $nativeLog 'NATIVE_ABI_SMOKE_PASS'
    Require-LogText $nativeLog 'CONTINUOUS_SIMULATION_PASS 10000 ticks'
    Require-LogText $nativeLog 'RETAINED_REPLAY_PASS 433/433'
    $state.nativeAbiAndReplay='PASS'; Write-State
    $state.foundationRecovery='RUNNING'; Write-State
    $foundationLog = Join-Path $run 'foundation-acceptance.log'
    Invoke-Logged (Join-Path $build 'Release/fortress_foundation_acceptance.exe') @() $foundationLog
    Require-LogText $foundationLog 'FOUNDATION_DEPENDENT_RESCUE_PASS'
    $state.foundationRecovery='PASS'; Write-State
    $state.boundaryExport='RUNNING'; Write-State
    $cl = (Get-Command cl.exe -CommandType Application | Select-Object -First 1).Source
    $boundary = Join-Path $run 'boundary-probe.exe'
    Invoke-Logged $cl @('/std:c++17','/EHsc','/O1','/DNDEBUG','/MD','/bigobj','/DDF_BUILD',('/I'+(Join-Path $root 'include')),(Join-Path $root 'validation/stage571/qualification.cpp'),('/Fo'+(Join-Path $run 'boundary.obj')),('/Fe'+$boundary)) (Join-Path $run 'boundary-build.log')
    Invoke-Logged $boundary @('exportManaged',$run) (Join-Path $run 'boundary-export.log')
    Require-LogText (Join-Path $run 'boundary-export.log') 'PASS Stage571 exportManaged'
    $fixtureHashes=[ordered]@{}
    foreach ($mode in @('strength','demolition')) { foreach ($suffix in @('initial','before','after','expected','journal')) {
        $name="$mode.$suffix"; $fixtureHashes[$name]=(Get-FileHash -LiteralPath (Join-Path $run $name) -Algorithm SHA256).Hash.ToLowerInvariant()
    }}
    $fixtureHashes | ConvertTo-Json -Depth 3 | Set-Content -LiteralPath (Join-Path $run 'boundary-fixtures-sha256.json') -Encoding UTF8
    $state.boundaryExport='PASS'; Write-State
    if ($NativeOnly) {
        Verify-FrozenInputs
        if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Native DLL changed during qualification.' }
        $state.frozenInputsAfter='PASS'
        $state.status='WINDOWS_NATIVE_PASS_UNITY_NOT_RUN'; Write-State
        Write-Host "Windows native gates passed; Unity remains NOT_RUN. Evidence: $run"
        return
    }
    $state.unityPlayerBuild='RUNNING'; Write-State
    $project = Join-Path $run 'UnityQualificationProject'
    $createLog = Join-Path $run 'unity-create.log'
    Invoke-UnityProcess $UnityEditor @('-batchmode','-nographics','-quit','-createProject',$project,'-logFile',$createLog) $createLog
    if (-not (Test-Path -LiteralPath (Join-Path $project 'ProjectSettings/ProjectVersion.txt'))) { throw 'Unity project initialization did not produce ProjectVersion.txt.' }
    $assets = Join-Path $project 'Assets'
    $plugin = Join-Path $assets 'Plugins/x86_64'
    $scripts = Join-Path $assets 'FortressEngine/Scripts'
    $editor = Join-Path $assets 'Editor'
    New-Item -ItemType Directory -Force -Path $plugin,$scripts,$editor | Out-Null
    Copy-Item -LiteralPath $dll -Destination (Join-Path $plugin 'FortressEngine.dll')
    Copy-Item -Path (Join-Path $root 'Unity/Assets/FortressEngine/Scripts/*.cs') -Destination $scripts
    $harness = Join-Path $root 'validation/platform'
    Copy-Item -LiteralPath (Join-Path $harness 'FortressPlatformLayouts.generated.cs'),(Join-Path $harness 'FortressPlatformSmoke.cs') -Destination $scripts
    Copy-Item -LiteralPath (Join-Path $root 'validation/stage572/Fortress2hSmoke.cs') -Destination $scripts
    $stagedSmoke=Join-Path $scripts 'FortressPlatformSmoke.cs'
    $smoke=[IO.File]::ReadAllText($stagedSmoke)
    $anchor='            VerifyFixtures(root);'
    if (!$smoke.Contains($anchor)) { throw 'Managed smoke insertion anchor missing.' }
    $smoke=$smoke.Replace($anchor,'            Fortress2hSmoke.Run(Arg("-feBoundaryRoot"), message => Debug.Log(message));'+[Environment]::NewLine+$anchor)
    [IO.File]::WriteAllText($stagedSmoke,$smoke,(New-Object System.Text.UTF8Encoding($false)))
    Copy-Item -LiteralPath (Join-Path $harness 'FortressPlatformBuild.cs') -Destination $editor
    $player = Join-Path $run 'Player/FortressQualification.exe'
    $buildProof = Join-Path $run 'unity-build-pass.txt'
    $unityBuildLog = Join-Path $run 'unity-build.log'
    Invoke-UnityProcess $UnityEditor @('-batchmode','-nographics','-quit','-projectPath',$project,'-buildTarget','Win64','-executeMethod','FortressPlatformBuild.Build','-fePlayer',$player,'-feBuildEvidence',$buildProof,'-logFile',$unityBuildLog) $unityBuildLog
    Require-LogText $buildProof 'UNITY_WINDOWS_PLAYER_BUILD_PASS'
    if (-not (Test-Path -LiteralPath $player)) { throw 'Unity standalone player missing.' }
    $builtPlugins = @(Get-ChildItem -LiteralPath (Join-Path $run 'Player') -Filter 'FortressEngine.dll' -File -Recurse)
    if ($builtPlugins.Count -ne 1 -or (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Player native DLL differs from qualified MSVC DLL.' }
    $state.playerDllSha256 = (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash
    $state.unityPlayerBuild='PASS'; Write-State
    $state.unityPlayerRuntime='RUNNING'; $state.memorySmoke='RUNNING'; $state.managed2h='RUNNING'; Write-State
    $runtimeProof = Join-Path $run 'unity-runtime-pass.txt'
    $runtimeLog = Join-Path $run 'unity-runtime.log'
    Invoke-UnityProcess $player @('-batchmode','-nographics','-logFile',$runtimeLog,'-feFixtureRoot',(Join-Path $root 'validation'),'-feEvidence',$runtimeProof,'-feBoundaryRoot',$run) $runtimeLog
    Require-LogText $runtimeProof 'UNITY_WINDOWS_PLAYER_PASS'
    foreach ($marker in @('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_STRUCTURAL_THERMAL_PASS','MANAGED_STRUCTURAL_PHASES_PASS','MANAGED_STRUCTURAL_MAGMA_PASS','MANAGED_STRUCTURAL_STRENGTH_PASS','MANAGED_ITEM_ENTHALPY_PASS','MANAGED_BASALT_RECOVERY_PASS','MANAGED_BASALT_PROVENANCE_PASS','MANAGED_FAIR_THERMAL_EGRESS_PASS','MANAGED_SHARED_THERMAL_EGRESS_PASS','MANAGED_RESUMABLE_THERMAL_EGRESS_PASS','MANAGED_RETAINED_REPLAY_PASS 433/433','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','WINDOWS_MEMORY_SMOKE_PASS samples=11','UNITY_WINDOWS_PLAYER_PASS')) { Require-LogText $runtimeLog $marker }
    Require-LogText $runtimeLog 'MANAGED_2H_BOUNDARY_PASS mode=strength tick=43 envelope=172 replay=PASS'
    Require-LogText $runtimeLog 'MANAGED_2H_BOUNDARY_PASS mode=demolition tick=56 envelope=172 replay=PASS'
    Require-LogText $runtimeLog 'MANAGED_2H_ALL_BOUNDARIES_PASS 2/2'
    $state.managed2h='PASS'; Write-State
    Require-LogText $runtimeProof 'feature=225'
    Require-LogText $runtimeProof 'memory_smoke=PASS'
    Require-LogText $runtimeProof 'coupled_heat=PASS'
    Require-LogText $runtimeProof 'coupled_phases=PASS'
    Require-LogText $runtimeProof 'coupled_magma=PASS'
    Require-LogText $runtimeProof 'coupled_strength=PASS'
    Require-LogText $runtimeProof 'item_enthalpy=PASS'
    Require-LogText $runtimeProof 'basalt_recovery=PASS'
    Require-LogText $runtimeProof 'basalt_provenance=PASS'
    Require-LogText $runtimeProof 'fair_thermal_egress=PASS'
    Require-LogText $runtimeProof 'shared_thermal_egress=PASS'
    $samples = @(Select-String -LiteralPath $runtimeLog -Pattern '^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)$')
    $expectedCycles = @(10,20,30,40,50,60,70,80,90,100,101)
    if ($samples.Count -ne $expectedCycles.Count) { throw 'Incomplete Windows process-memory samples.' }
    $private = @()
    for ($i=0; $i -lt $samples.Count; $i++) {
        $m = $samples[$i].Matches[0]
        if ([int]$m.Groups[1].Value -ne $expectedCycles[$i] -or [uint64]$m.Groups[2].Value -eq 0 -or [uint64]$m.Groups[3].Value -eq 0) { throw 'Invalid Windows process-memory sample.' }
        $private += [uint64]$m.Groups[2].Value
    }
    $peak = ($private | Measure-Object -Maximum).Maximum
    if (($peak - $private[0]) -gt 64MB) { throw 'Windows private-memory smoke growth exceeded 64 MiB.' }
    Verify-FrozenInputs
    if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $state.dllSha256 -or (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Native DLL changed during qualification.' }
    foreach ($name in $fixtureHashes.Keys) {
        if ((Get-FileHash -LiteralPath (Join-Path $run $name) -Algorithm SHA256).Hash.ToLowerInvariant() -cne $fixtureHashes[$name]) { throw "Boundary fixture changed: $name" }
    }
    $state.frozenInputsAfter='PASS'
    $state.memorySmoke='PASS'; $state.unityPlayerRuntime='PASS'; $state.status='WINDOWS_UNITY_PLATFORM_PASS'; Write-State
    Write-Host "Windows and standalone Unity qualification gates passed. Evidence: $run"
} catch {
    foreach ($key in @('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke','managed2h','boundaryExport')) { if ($state[$key] -eq 'RUNNING') { $state[$key]='FAIL_OR_BLOCKED' } }
    $state.status='FAIL_OR_BLOCKED'; $state.failure=$_.ToString(); Write-State
    throw
} finally {
    try { Write-EvidenceBundle } catch { Write-Warning "Evidence bundle creation failed: $_. Return the raw evidence directory $run instead." }
}
 -and $_ -cne 'validation/stage571/qualification.cpp' })
    if ($LASTEXITCODE -ne 0) { throw 'Cannot enumerate probe dependencies.' }
    $head = (& git -C $root rev-parse HEAD)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot identify checkout commit.' }
    $state.checkoutCommit = [string]$head
    & git -C $root merge-base --is-ancestor $base HEAD
    if ($LASTEXITCODE -ne 0) { throw 'Accepted production revision is not an ancestor of checkout.' }
    # Permit only exact candidate engine and test blobs; historical baseline remains unchanged.
    & git -C $root diff --quiet $base HEAD -- @paths ':(exclude)tests/physical_bridge_atomic.cpp' ':(exclude)src/engine.cpp'
    if ($LASTEXITCODE -ne 0) { throw 'Accepted production or managed input differs.' }
    # Enumerate exact fixture triples from the accepted tree; compare the
    # complete tracked inventory as well as file content before/after.
    $baseFixtures = @(& git -C $root ls-tree -r --name-only $base -- validation | Where-Object { $_ -match '\.(initial|journal|expected)$' })
    if ($LASTEXITCODE -ne 0 -or @($baseFixtures | Where-Object { $_ -match '\.initial$' }).Count -ne 433 -or $baseFixtures.Count -ne 1299) { throw 'Accepted fixture inventory mismatch.' }
    $currentFixtures = @(Get-ChildItem -LiteralPath (Join-Path $root 'validation') -Recurse -File | Where-Object { $_.Extension -cin @('.initial','.journal','.expected') } | ForEach-Object { $_.FullName.Substring($root.TrimEnd('\','/').Length+1).Replace('\','/') })
    if (@(Compare-Object ($baseFixtures | Sort-Object) ($currentFixtures | Sort-Object) -CaseSensitive).Count) { throw 'Fixture inventory differs.' }
    $tracked = @(& git -C $root ls-tree -r --name-only $base -- @paths)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot enumerate production inputs.' }
    $all = @($tracked + $baseFixtures | Sort-Object -Unique)
    $hashes = [ordered]@{}
    foreach ($name in $all) {
        $file = Join-Path $root $name
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing input: $name" }
        # Git filters normalize checkout CRLF for comparison to the exact blob.
        $blob = (& git -C $root hash-object "--path=$name" -- $file)
        if ($LASTEXITCODE -ne 0) { throw "Cannot hash input: $name" }
        if ($name -ceq 'src/engine.cpp') {
            $expected = $state.candidateEngineBlob
            $headBlob = (& git -C $root rev-parse "HEAD:$name")
            if ($LASTEXITCODE -ne 0 -or $headBlob -ne $expected) { throw 'Candidate engine blob differs.' }
        } elseif ($name -ceq 'tests/physical_bridge_atomic.cpp') {
            $expected = $state.portabilityTestBlob
            $headBlob = (& git -C $root rev-parse "HEAD:$name")
            if ($LASTEXITCODE -ne 0 -or $headBlob -ne $expected) { throw 'Portability test blob differs from exact candidate.' }
        } else { $expected = (& git -C $root rev-parse "${base}:$name") }
        if ($LASTEXITCODE -ne 0 -or $blob -ne $expected) { throw "Input differs: $name" }
        $hashes[$name] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
    }
    $serialized = ConvertTo-Json -InputObject $hashes -Depth 3 -Compress
    if ($null -eq $script:inputHashes) {
        $script:inputHashes = $serialized
        $serialized | Set-Content -LiteralPath (Join-Path $run 'current-input-sha256.json') -Encoding UTF8
    } elseif ($serialized -cne $script:inputHashes) { throw 'Input bytes changed during qualification.' }
    $state.manifestSha256 = (Get-FileHash -LiteralPath (Join-Path $run 'current-input-sha256.json') -Algorithm SHA256).Hash.ToLowerInvariant()
    $state.registrySha256 = (Get-FileHash -LiteralPath $registryPath -Algorithm SHA256).Hash.ToLowerInvariant()
}
function Add-Receipt { param([string]$Log,[int]$Code)
    [void]$receipts.Add([ordered]@{log=(Split-Path -Leaf $Log); exitCode=$Code})
    ConvertTo-Json -InputObject @($receipts.ToArray()) -Depth 4 | Set-Content -LiteralPath (Join-Path $run 'process-exits.json') -Encoding UTF8
}
function Write-EvidenceBundle {
    # Only small qualification artifacts; never package the build tree, Unity cache or player.
    $names = @('qualification-status.json','current-input-sha256.json','process-exits.json','cmake-version.log','configure.log','native-preflight-build.log','portability-preflight-build.log','build.log','native-ctest.xml','native-ctest.log','native-consumer.log','foundation-acceptance.log','unity-create.log','unity-build.log','unity-build-pass.txt','unity-runtime.log','unity-runtime-pass.txt')
    $files = @(); $hashes = [ordered]@{}
    foreach ($name in $names) {
        $file = Join-Path $run $name
        if (Test-Path -LiteralPath $file -PathType Leaf) { $files += $file; $hashes[$name]=(Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() }
    }
    $index = Join-Path $run 'evidence-sha256.json'
    [ordered]@{version=$state.version; files=$hashes} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath $index -Encoding UTF8
    $files += $index
    $bundle = Join-Path $run 'platform-evidence.zip'
    Compress-Archive -LiteralPath $files -DestinationPath $bundle -Force
    Write-Host "Return this evidence bundle: $bundle"
}
function Write-State { $state | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath $statePath -Encoding UTF8 }
function Invoke-Logged {
    param([string]$Exe,[string[]]$Arguments,[string]$Log)
    Write-Host "Running $Exe -> $Log"
    # Use the call operator with array arguments; logs from both streams are preserved.
    # Windows PowerShell 5 treats redirected native stderr as ErrorRecord, so scope Continue
    # here and rely on the actual native exit code (not stderr warnings) for success.
    $saved = $ErrorActionPreference
    try {
        $ErrorActionPreference = 'Continue'
        & $Exe @Arguments 2>&1 | Tee-Object -FilePath $Log
        $code = $LASTEXITCODE
    } finally { $ErrorActionPreference = $saved }
    Add-Receipt $Log $code
    if ($code -ne 0) { throw "$Exe failed with exit $code; see $Log" }
}
function Invoke-UnityProcess {
    param([string]$Exe,[string[]]$Arguments,[string]$Log)
    # All values are discrete Windows argv elements. Reject embedded quotes; the
    # Windows file paths used here never need them. Escape trailing backslashes.
    $quoted = foreach ($arg in $Arguments) {
        if ($arg.Contains('"')) { throw 'Embedded double quote in Unity argument.' }
        '"' + ($arg -replace '(\\+)$','$1$1') + '"'
    }
    Write-Host "Running $Exe -> $Log"
    $p = Start-Process -FilePath $Exe -ArgumentList ($quoted -join ' ') -PassThru
    try {
        if (-not $p.WaitForExit($UnityTimeoutSeconds * 1000)) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            throw "Unity process deadline exceeded; see $Log"
        }
        Add-Receipt $Log $p.ExitCode
        if ($p.ExitCode -ne 0) { throw "Unity exited $($p.ExitCode); see $Log" }
    } finally { $p.Dispose() }
}
function Require-LogText { param([string]$File,[string]$Text) if (-not (Test-Path -LiteralPath $File) -or -not (Select-String -LiteralPath $File -SimpleMatch $Text -Quiet)) { throw "Required evidence absent: $Text in $File" } }
Write-State
try {
    if ($VerifyInputsOnly) {
        $state.sourceSha256 = (Get-FileHash -LiteralPath (Join-Path $root 'src/engine.cpp') -Algorithm SHA256).Hash.ToLowerInvariant()
        Verify-FrozenInputs
        $state.frozenInputsBefore='PASS'
        Verify-FrozenInputs
        $state.frozenInputsAfter='PASS'
        $state.status='INPUTS_VERIFIED_UNITY_NOT_RUN'; Write-State
        Write-Host "PASS current Unity qualification input verification: $run"
        return
    }
    $cmake = (Get-Command cmake -CommandType Application | Select-Object -First 1).Source
    $ctest = (Get-Command ctest -CommandType Application | Select-Object -First 1).Source
    $state.sourceSha256 = (Get-FileHash -LiteralPath (Join-Path $root 'src/engine.cpp') -Algorithm SHA256).Hash.ToLowerInvariant()
    Verify-FrozenInputs
    $state.frozenInputsBefore='PASS'; Write-State
    $state.nativeBuild='RUNNING'; Write-State
    Invoke-Logged $cmake @('--version') (Join-Path $run 'cmake-version.log')
    Invoke-Logged $cmake @('-S',$root,'-B',$build,'-G','Visual Studio 17 2022','-A','x64','-DBUILD_TESTING=ON','-DFE_PLATFORM_QUALIFICATION=ON','-DCMAKE_CXX_FLAGS_RELEASE=/O1 /DNDEBUG /MD /bigobj') (Join-Path $run 'configure.log')
    # Fail early on shared engine/linkage errors before building every direct-source test.
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--target','FortressEngine','fortress_platform_probe','--parallel',[string]$Jobs) (Join-Path $run 'native-preflight-build.log')
    # The six original MSVC string-header failures are covered explicitly.
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--target','structural_scalable_workshop_tests','structural_construction_scheduling_tests','structural_rescue_ablation_tests','structural_rescue_adaptive_tests','structural_rescue_capacity_tests','structural_rescue_deadline_tests','--parallel',[string]$Jobs) (Join-Path $run 'portability-preflight-build.log')
    Invoke-Logged $cmake @('--build',$build,'--config','Release','--parallel',[string]$Jobs) (Join-Path $run 'build.log')
    $dll = Join-Path $build 'Release/FortressEngine.dll'
    $probe = Join-Path $build 'Release/fortress_platform_probe.exe'
    if (-not (Test-Path -LiteralPath $dll) -or -not (Test-Path -LiteralPath $probe)) { throw 'Native DLL or public ABI probe missing.' }
    $state.dllSha256 = (Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash
    $state.nativeBuild='PASS'; Write-State
    $state.ctest='RUNNING'; Write-State
    $junit = Join-Path $run 'native-ctest.xml'
    Invoke-Logged $ctest @('--test-dir',$build,'-C','Release','--output-on-failure','--no-tests=error','--timeout','900','-j',[string]$TestJobs,'--output-junit',$junit) (Join-Path $run 'native-ctest.log')
    [xml]$results = Get-Content -LiteralPath $junit -Raw
    $cases = @($results.SelectNodes('//testcase'))
    if ($cases.Count -ne 589 -or @($cases | Where-Object { $_.status -ne 'run' }).Count -ne 0 -or @($cases | ForEach-Object { $_.name } | Sort-Object -Unique).Count -ne 589 -or @($results.SelectNodes('//testcase/failure | //testcase/error | //testcase/skipped')).Count -ne 0) { throw 'The complete 589-case native CTest gate did not pass.' }
    $registry = Get-Content -LiteralPath $registryPath -Raw | ConvertFrom-Json
    $expectedTests = @($registry.PSObject.Properties | ForEach-Object { foreach ($test in $_.Value) { [string]$test } } | Sort-Object)
    $actualTests = @($cases | ForEach-Object { [string]$_.name } | Sort-Object)
    if ($expectedTests.Count -ne 589 -or @(Compare-Object -ReferenceObject $expectedTests -DifferenceObject $actualTests -CaseSensitive).Count -ne 0) { throw 'CTest names differ from the frozen 589-test inventory.' }
    $state.ctest='PASS'; Write-State
    $state.nativeAbiAndReplay='RUNNING'; Write-State
    $nativeLog = Join-Path $run 'native-consumer.log'
    Invoke-Logged $probe @('--fixtures',(Join-Path $root 'validation')) $nativeLog
    Require-LogText $nativeLog 'ALL_NATIVE_EXPORTS_PASS 292'
    Require-LogText $nativeLog 'NATIVE_ABI_SMOKE_PASS'
    Require-LogText $nativeLog 'CONTINUOUS_SIMULATION_PASS 10000 ticks'
    Require-LogText $nativeLog 'RETAINED_REPLAY_PASS 433/433'
    $state.nativeAbiAndReplay='PASS'; Write-State
    $state.foundationRecovery='RUNNING'; Write-State
    $foundationLog = Join-Path $run 'foundation-acceptance.log'
    Invoke-Logged (Join-Path $build 'Release/fortress_foundation_acceptance.exe') @() $foundationLog
    Require-LogText $foundationLog 'FOUNDATION_DEPENDENT_RESCUE_PASS'
    $state.foundationRecovery='PASS'; Write-State
    if ($NativeOnly) {
        Verify-FrozenInputs
        if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Native DLL changed during qualification.' }
        $state.frozenInputsAfter='PASS'
        $state.status='WINDOWS_NATIVE_PASS_UNITY_NOT_RUN'; Write-State
        Write-Host "Windows native gates passed; Unity remains NOT_RUN. Evidence: $run"
        return
    }
    $state.unityPlayerBuild='RUNNING'; Write-State
    $project = Join-Path $run 'UnityQualificationProject'
    $createLog = Join-Path $run 'unity-create.log'
    Invoke-UnityProcess $UnityEditor @('-batchmode','-nographics','-quit','-createProject',$project,'-logFile',$createLog) $createLog
    if (-not (Test-Path -LiteralPath (Join-Path $project 'ProjectSettings/ProjectVersion.txt'))) { throw 'Unity project initialization did not produce ProjectVersion.txt.' }
    $assets = Join-Path $project 'Assets'
    $plugin = Join-Path $assets 'Plugins/x86_64'
    $scripts = Join-Path $assets 'FortressEngine/Scripts'
    $editor = Join-Path $assets 'Editor'
    New-Item -ItemType Directory -Force -Path $plugin,$scripts,$editor | Out-Null
    Copy-Item -LiteralPath $dll -Destination (Join-Path $plugin 'FortressEngine.dll')
    Copy-Item -Path (Join-Path $root 'Unity/Assets/FortressEngine/Scripts/*.cs') -Destination $scripts
    $harness = Join-Path $root 'validation/platform'
    Copy-Item -LiteralPath (Join-Path $harness 'FortressPlatformLayouts.generated.cs'),(Join-Path $harness 'FortressPlatformSmoke.cs') -Destination $scripts
    Copy-Item -LiteralPath (Join-Path $harness 'FortressPlatformBuild.cs') -Destination $editor
    $player = Join-Path $run 'Player/FortressQualification.exe'
    $buildProof = Join-Path $run 'unity-build-pass.txt'
    $unityBuildLog = Join-Path $run 'unity-build.log'
    Invoke-UnityProcess $UnityEditor @('-batchmode','-nographics','-quit','-projectPath',$project,'-buildTarget','Win64','-executeMethod','FortressPlatformBuild.Build','-fePlayer',$player,'-feBuildEvidence',$buildProof,'-logFile',$unityBuildLog) $unityBuildLog
    Require-LogText $buildProof 'UNITY_WINDOWS_PLAYER_BUILD_PASS'
    if (-not (Test-Path -LiteralPath $player)) { throw 'Unity standalone player missing.' }
    $builtPlugins = @(Get-ChildItem -LiteralPath (Join-Path $run 'Player') -Filter 'FortressEngine.dll' -File -Recurse)
    if ($builtPlugins.Count -ne 1 -or (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Player native DLL differs from qualified MSVC DLL.' }
    $state.playerDllSha256 = (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash
    $state.unityPlayerBuild='PASS'; Write-State
    $state.unityPlayerRuntime='RUNNING'; $state.memorySmoke='RUNNING'; Write-State
    $runtimeProof = Join-Path $run 'unity-runtime-pass.txt'
    $runtimeLog = Join-Path $run 'unity-runtime.log'
    Invoke-UnityProcess $player @('-batchmode','-nographics','-logFile',$runtimeLog,'-feFixtureRoot',(Join-Path $root 'validation'),'-feEvidence',$runtimeProof) $runtimeLog
    Require-LogText $runtimeProof 'UNITY_WINDOWS_PLAYER_PASS'
    foreach ($marker in @('MANAGED_LAYOUT_PASS 39 structures 274 fields','UNITY_LIFECYCLE_PASS','MANAGED_GUARD_SNAPSHOT_PASS','MANAGED_ROUTE_HISTORY_PASS','MANAGED_STRUCTURAL_THERMAL_PASS','MANAGED_STRUCTURAL_PHASES_PASS','MANAGED_STRUCTURAL_MAGMA_PASS','MANAGED_STRUCTURAL_STRENGTH_PASS','MANAGED_ITEM_ENTHALPY_PASS','MANAGED_BASALT_RECOVERY_PASS','MANAGED_BASALT_PROVENANCE_PASS','MANAGED_FAIR_THERMAL_EGRESS_PASS','MANAGED_SHARED_THERMAL_EGRESS_PASS','MANAGED_RESUMABLE_THERMAL_EGRESS_PASS','MANAGED_RETAINED_REPLAY_PASS 433/433','MANAGED_SUSTAINED_PASS 20000 ticks','MANAGED_CONTINUOUS_PASS 10000 additional ticks','WINDOWS_MEMORY_SMOKE_PASS samples=11','UNITY_WINDOWS_PLAYER_PASS')) { Require-LogText $runtimeLog $marker }
    Require-LogText $runtimeProof 'memory_smoke=PASS'
    Require-LogText $runtimeProof 'coupled_heat=PASS'
    Require-LogText $runtimeProof 'coupled_phases=PASS'
    Require-LogText $runtimeProof 'coupled_magma=PASS'
    Require-LogText $runtimeProof 'coupled_strength=PASS'
    Require-LogText $runtimeProof 'item_enthalpy=PASS'
    Require-LogText $runtimeProof 'basalt_recovery=PASS'
    Require-LogText $runtimeProof 'basalt_provenance=PASS'
    Require-LogText $runtimeProof 'fair_thermal_egress=PASS'
    Require-LogText $runtimeProof 'shared_thermal_egress=PASS'
    $samples = @(Select-String -LiteralPath $runtimeLog -Pattern '^WINDOWS_MEMORY_SAMPLE cycle=(\d+) privateBytes=(\d+) workingSetBytes=(\d+)$')
    $expectedCycles = @(10,20,30,40,50,60,70,80,90,100,101)
    if ($samples.Count -ne $expectedCycles.Count) { throw 'Incomplete Windows process-memory samples.' }
    $private = @()
    for ($i=0; $i -lt $samples.Count; $i++) {
        $m = $samples[$i].Matches[0]
        if ([int]$m.Groups[1].Value -ne $expectedCycles[$i] -or [uint64]$m.Groups[2].Value -eq 0 -or [uint64]$m.Groups[3].Value -eq 0) { throw 'Invalid Windows process-memory sample.' }
        $private += [uint64]$m.Groups[2].Value
    }
    $peak = ($private | Measure-Object -Maximum).Maximum
    if (($peak - $private[0]) -gt 64MB) { throw 'Windows private-memory smoke growth exceeded 64 MiB.' }
    Verify-FrozenInputs
    if ((Get-FileHash -LiteralPath $dll -Algorithm SHA256).Hash -ne $state.dllSha256 -or (Get-FileHash -LiteralPath $builtPlugins[0].FullName -Algorithm SHA256).Hash -ne $state.dllSha256) { throw 'Native DLL changed during qualification.' }
    $state.frozenInputsAfter='PASS'
    $state.memorySmoke='PASS'; $state.unityPlayerRuntime='PASS'; $state.status='WINDOWS_UNITY_PLATFORM_PASS'; Write-State
    Write-Host "Windows and standalone Unity qualification gates passed. Evidence: $run"
} catch {
    foreach ($key in @('nativeBuild','ctest','nativeAbiAndReplay','foundationRecovery','unityPlayerBuild','unityPlayerRuntime','memorySmoke')) { if ($state[$key] -eq 'RUNNING') { $state[$key]='FAIL_OR_BLOCKED' } }
    $state.status='FAIL_OR_BLOCKED'; $state.failure=$_.ToString(); Write-State
    throw
} finally {
    try { Write-EvidenceBundle } catch { Write-Warning "Evidence bundle creation failed: $_. Return the raw evidence directory $run instead." }
}

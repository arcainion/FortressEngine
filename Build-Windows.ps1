$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
function Invoke-Checked { param([string]$Exe,[string[]]$Arguments) & $Exe @Arguments; if ($LASTEXITCODE -ne 0) { throw "$Exe failed: $LASTEXITCODE" } }
Invoke-Checked cmake @('-S','.','-B','build-win','-G','Visual Studio 17 2022','-A','x64')
Invoke-Checked cmake @('--build','build-win','--config','Release','--parallel')
Invoke-Checked ctest @('--test-dir','build-win','-C','Release','--output-on-failure')
$dest = 'Unity/Assets/Plugins/x86_64'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item 'build-win/Release/FortressEngine.dll' $dest -Force
Write-Host "Build and tests passed; DLL staged in $dest"

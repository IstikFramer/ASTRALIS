$ErrorActionPreference='Stop'
$root=Join-Path $env:RUNNER_TEMP ('AstralisUpgrade-'+[Guid]::NewGuid().ToString('N'))
$oldDir=Join-Path $root 'old'
$game=Join-Path $root 'game'
$status=Join-Path $root 'state.txt'
$null=New-Item -ItemType Directory -Force -Path $root
$oldSetup=Join-Path $root 'previous.exe'
$base='https://github.com/IstikFramer/ASTRALIS/releases/download/'
function Assert($condition,$message){if(!$condition){throw $message}}
function Install($setup){
 $p=Start-Process -FilePath $setup -ArgumentList @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/TASKS=""',('/DIR="'+$oldDir+'"')) -Wait -PassThru
 Assert ($p.ExitCode -eq 0) "Installer failed: $($p.ExitCode)"
}
try{
 Invoke-WebRequest -UseBasicParsing -Uri ($base+'launcher-v0.4.2/ASTRALIS_Launcher_Setup.exe') -OutFile $oldSetup -TimeoutSec 120
 Install $oldSetup
 $exe=Join-Path $oldDir 'ASTRALIS_Launcher.exe'
 $oldUpdater=Join-Path $oldDir 'updater.ps1'
 Assert (Test-Path -LiteralPath $oldUpdater) 'Previous updater missing'
 $oldHash=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
 $found=$false
 for($i=0;$i -lt 6;$i++){
  & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $oldUpdater -Mode Poll -Root $game -Status $status -LauncherVersion 0.4.2
  $code=$LASTEXITCODE
  if(Test-Path -LiteralPath $status){
   $lines=@(Get-Content -LiteralPath $status -Encoding UTF8)
   if($code -eq 0 -and $lines.Count -ge 5 -and $lines[4] -eq '0.5.5'){$found=$true;break}
   $lines | Write-Host
  }
  Start-Sleep -Seconds 5
 }
 Assert $found 'The released 0.4.2 updater did not detect the actual public 0.5.5 release.'
 Write-Host 'PASS: old updater discovered new release without manual URL.'
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $oldUpdater -Mode LauncherInstall -Root $game -Status $status -LauncherVersion 0.4.2
 $code=$LASTEXITCODE
 $lines=@(Get-Content -LiteralPath $status -Encoding UTF8)
 $lines | Write-Host
 Assert ($code -eq 0 -and $lines[0] -eq 'launcher_restart') 'Old updater failed to retrieve and validate new installer.'
 $download=$lines[3]
 Assert (Test-Path -LiteralPath $download) 'Verified download missing'
 Assert ((Get-FileHash -LiteralPath $download -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath 'dist/ASTRALIS_Launcher_Setup.exe' -Algorithm SHA256).Hash) 'Public installer differs from CI output'
 Write-Host 'PASS: old updater downloaded new release and verified SHA-256.'
 $oldHelper=Join-Path $root 'apply-previous.ps1'
 Copy-Item -LiteralPath (Join-Path $oldDir 'apply-update.ps1') -Destination $oldHelper
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $oldHelper -Installer $download -InstallDirectory $oldDir -LogDirectory $root -ExpectedVersion '0.5.5' -RestartSmoke
 $code=$LASTEXITCODE
 Get-Content -LiteralPath (Join-Path $root 'launcher-update.log') | Write-Host
 Assert ($code -eq 0) "Previous released helper failed silent update: $code"
 Assert ((Get-Content -LiteralPath (Join-Path $root 'update-result.txt') -Raw) -eq 'success') 'Previous helper did not confirm successful restart.'
 $newHash=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
 Assert ($oldHash -ne $newHash) 'Launcher binary did not change'
 Assert ($newHash -eq (Get-FileHash -LiteralPath 'build/ASTRALIS_Launcher.exe' -Algorithm SHA256).Hash) 'Installed launcher does not match 0.5.5 build'
 $p=Start-Process -FilePath $exe -ArgumentList '--smoke-test' -Wait -PassThru
 Assert ($p.ExitCode -eq 0) 'Upgraded launcher smoke test failed'
 Write-Host 'PASS: real release 0.4.2 -> 0.5.5 upgrade and launch smoke test.'
}finally{
 Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
}
exit 0

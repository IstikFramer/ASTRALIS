$ErrorActionPreference='Stop'
$root=Join-Path $env:RUNNER_TEMP ('AstralisSilent-'+[Guid]::NewGuid().ToString('N'))
$oldDir=Join-Path $root 'old'
$null=New-Item -ItemType Directory -Force -Path $root
$oldSetup=Join-Path $root 'previous.exe'
$helper=(Resolve-Path launcher/apply-update.ps1).Path
$newSetup=(Resolve-Path dist/ASTRALIS_Launcher_Setup.exe).Path
function Assert($condition,$message){if(!$condition){throw $message}}
try{
 Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/IstikFramer/ASTRALIS/releases/download/launcher-v0.3.0/ASTRALIS_Launcher_Setup.exe' -OutFile $oldSetup -TimeoutSec 120
 $p=Start-Process -FilePath $oldSetup -ArgumentList @('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/TASKS=""',('/DIR="'+$oldDir+'"')) -Wait -PassThru
 Assert ($p.ExitCode -eq 0) 'Could not install previous version.'
 $exe=Join-Path $oldDir 'ASTRALIS_Launcher.exe'
 $oldHash=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $helper -Installer $newSetup -InstallDirectory $oldDir -LogDirectory $root -ExpectedVersion '0.4.0' -RestartSmoke
 $code=$LASTEXITCODE
 Get-Content -LiteralPath (Join-Path $root 'launcher-update.log') | Write-Host
 Assert ($code -eq 0) "Silent update helper failed: $code"
 Assert ((Get-Content -LiteralPath (Join-Path $root 'update-result.txt') -Raw) -eq 'success') 'Expected successful silent update.'
 Assert ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -ne $oldHash) 'Binary did not change.'
 Assert ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath 'build/ASTRALIS_Launcher.exe' -Algorithm SHA256).Hash) 'Installed binary is different from the new build.'
 Write-Host 'PASS: silent real installer, replacement of old binary, WebView2 smoke, and restart.'
 # Deliberately use a Windows program which exits without installing the requested version.
 # This proves that a failed version check restores the previously working client files.
 $newHash=(Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
 $bad=Join-Path $root 'invalid-installer.exe'
 Copy-Item -LiteralPath "$env:SystemRoot\System32\where.exe" -Destination $bad
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $helper -Installer $bad -InstallDirectory $oldDir -LogDirectory $root -ExpectedVersion '99.0.0' -NoRestart
 $code=$LASTEXITCODE
 Assert ($code -ne 0) 'Failure injection unexpectedly passed.'
 Assert ((Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash -eq $newHash) 'Rollback changed working binary.'
 Assert ((Get-Content -LiteralPath (Join-Path $oldDir 'launcher-version.txt') -Raw).Trim() -eq '0.4.0') 'Rollback did not preserve the current version.'
 $p=Start-Process -FilePath $exe -ArgumentList '--smoke-test' -Wait -PassThru
 Assert ($p.ExitCode -eq 0) 'Restored launcher failed to start.'
 Write-Host 'PASS: failed silent installation preserves a working launcher.'
}finally{
 if(Test-Path (Join-Path $root 'launcher-update.log')){Get-Content (Join-Path $root 'launcher-update.log') | Write-Host}
 Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
}
exit 0

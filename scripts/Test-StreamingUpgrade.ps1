$ErrorActionPreference='Stop'
$root=Join-Path $env:RUNNER_TEMP ('AstralisTransfer-'+[Guid]::NewGuid().ToString('N'))
$null=New-Item -ItemType Directory -Force -Path $root
$status=Join-Path $root 'status.txt'
$updater=(Resolve-Path launcher/updater.ps1).Path
function Assert($condition,$message){if(!$condition){throw $message}}
try{
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $updater -Mode LauncherInstall -Root (Join-Path $root 'game') -Status $status -LauncherVersion 0.4.0 -LimitMB 1
 $code=$LASTEXITCODE
 $s=@(Get-Content -LiteralPath $status -Encoding UTF8);$s | Write-Host
 Assert ($code -eq 0 -and $s[0] -eq 'launcher_restart') 'Streaming update download failed.'
 Assert ($s[4] -eq '0.4.1') 'Unexpected release version.'
 Assert ([long]$s[9] -gt 0 -and [long]$s[9] -eq [long]$s[10]) 'Transfer byte counters do not match.'
 Assert ($s[13] -eq 'restart') 'Wrong final update phase.'
 Assert ((Get-FileHash -LiteralPath $s[3] -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath 'dist/ASTRALIS_Launcher_Setup.exe' -Algorithm SHA256).Hash) 'Downloaded bytes are not identical to the release.'
 Write-Host 'PASS: new streaming downloader, throttle, real byte counters and release hash.'
}finally{Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue}
exit 0

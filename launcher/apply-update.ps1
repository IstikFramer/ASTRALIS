param(
 [Parameter(Mandatory=$true)][string]$Installer,
 [Parameter(Mandatory=$true)][string]$InstallDirectory,
 [int]$WaitPid=0,
 [Parameter(Mandatory=$true)][string]$LogDirectory,
 [string]$ExpectedVersion='',
 [switch]$NoRestart,
 [switch]$RestartSmoke,
 [switch]$StartInTray
)
$ErrorActionPreference='Stop'
$root=[IO.Path]::GetFullPath($InstallDirectory)
$installerPath=[IO.Path]::GetFullPath($Installer)
$exe=Join-Path $root 'ASTRALIS_Launcher.exe'
$null=New-Item -ItemType Directory -Force -Path $LogDirectory
$log=Join-Path $LogDirectory 'launcher-update.log'
$result=Join-Path $LogDirectory 'update-result.txt'
$backup=Join-Path $LogDirectory ('backup-'+[Guid]::NewGuid().ToString('N'))
$names=@('ASTRALIS_Launcher.exe','WebView2Loader.dll','updater.ps1','apply-update.ps1','launcher-version.txt','ui','landscape.png','hero.png')
$backupReady=$false;$ok=$false;$restored=$false
function Log($message){Add-Content -LiteralPath $log -Value ("["+[DateTime]::Now.ToString('s')+"] "+$message) -Encoding UTF8}
function Smoke($file){
 $p=Start-Process -FilePath $file -ArgumentList '--smoke-test' -WorkingDirectory $root -PassThru
 if(!$p.WaitForExit(80000)){try{$p.Kill()}catch{};throw 'New launcher startup test timed out.'}
 if($p.ExitCode -ne 0){throw "New launcher startup test failed: $($p.ExitCode)"}
}
try{
 if(!(Test-Path -LiteralPath $exe -PathType Leaf)){throw 'Existing launcher was not found.'}
 if(!(Test-Path -LiteralPath $installerPath -PathType Leaf)){throw 'Verified installer was not found.'}
 if($WaitPid -gt 0){
  $old=Get-Process -Id $WaitPid -ErrorAction SilentlyContinue
  if($old -and !$old.WaitForExit(45000)){throw 'Previous launcher did not close.'}
 }
 $null=New-Item -ItemType Directory -Path $backup
 foreach($name in $names){
  $src=Join-Path $root $name
  if(Test-Path -LiteralPath $src){Copy-Item -LiteralPath $src -Destination (Join-Path $backup $name) -Recurse -Force}
 }
 $backupReady=$true
 Log 'Starting silent installation.'
 $args=@('/VERYSILENT','/SUPPRESSMSGBOXES','/NORESTART','/SP-','/CLOSEAPPLICATIONS','/NORESTARTAPPLICATIONS',('/DIR="'+$root+'"'),('/LOG="'+(Join-Path $LogDirectory 'inno-update.log')+'"'))
 $p=Start-Process -FilePath $installerPath -ArgumentList $args -PassThru
 if(!$p.WaitForExit(300000)){throw 'Installer timed out. Backup retained; no restart attempted while installer may be running.'}
 if($p.ExitCode -ne 0){throw "Installer returned $($p.ExitCode)."}
 if($ExpectedVersion -and ((Get-Content -LiteralPath (Join-Path $root 'launcher-version.txt') -Raw).Trim() -ne $ExpectedVersion)){throw 'Installed version does not match the requested release.'}
 Smoke $exe
 $ok=$true
 Log 'Silent installation and WebView2 startup test passed.'
 [IO.File]::WriteAllText($result,'success')
 Remove-Item -LiteralPath $backup -Recurse -Force -ErrorAction SilentlyContinue
}catch{
 $message=$_.Exception.Message
 Log $message
 if($backupReady -and $message -notmatch 'timed out\. Backup retained'){
  try{
   foreach($name in $names){
    $dst=Join-Path $root $name;$src=Join-Path $backup $name
    if(Test-Path -LiteralPath $dst){Remove-Item -LiteralPath $dst -Recurse -Force}
    if(Test-Path -LiteralPath $src){Copy-Item -LiteralPath $src -Destination $dst -Recurse -Force}
   }
   $restored=$true;Log 'Previous application files restored.'
  }catch{Log ('Rollback failed: '+$_.Exception.Message)}
 }
 [IO.File]::WriteAllText($result,('failure: '+$message))
}
if(($ok -or $restored) -and !$NoRestart){
 try{
  if($RestartSmoke){Smoke $exe;Log 'Automatic restart smoke test passed.'}
  else{if($StartInTray){Start-Process -FilePath $exe -WorkingDirectory $root -ArgumentList '--tray'}else{Start-Process -FilePath $exe -WorkingDirectory $root}}
 }catch{Log ('Restart failed: '+$_.Exception.Message);exit 2}
}
if(!$ok){exit 1}
exit 0

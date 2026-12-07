param(
 [ValidateSet('Check','Install','Play','Poll','LauncherInstall')][string]$Mode='Check',
 [Parameter(Mandatory=$true)][string]$Root,
 [Parameter(Mandatory=$true)][string]$Status,
 [string]$FixtureDirectory='',
 [string]$LauncherVersion='',
 [ValidateRange(0,1000)][int]$LimitMB=0,
 [ValidateSet('ru','en')][string]$Language='ru'
)
$ErrorActionPreference='Stop'
$ProgressPreference='SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol=[Net.SecurityProtocolType]::Tls12
$utf8=New-Object System.Text.UTF8Encoding($false)
$base='https://github.com/IstikFramer/ASTRALIS-Game/releases/download/civilization-current/'
$script:launcherAvailable='?'
$script:gameVersion='?';$script:installedGame='?'
$script:newsTitle='';$script:newsNotes='';$script:updateNotes='';$script:updateSize=0
$script:received=[long]0;$script:total=[long]0;$script:rate=[long]0;$script:eta=-1;$script:phase=''
function Report($state,$percent,$title,$detail) {
 $data=@($state,[string]$percent,($title -replace '[\r\n]',' '),($detail -replace '[\r\n]',' '),$script:launcherAvailable,($script:newsTitle -replace '[\r\n]',' '),($script:newsNotes -replace '[\r\n]',' '),($script:updateNotes -replace '[\r\n]',' '),$script:updateSize,$script:received,$script:total,$script:rate,$script:eta,$script:phase,$script:gameVersion,$script:installedGame) -join [Environment]::NewLine
 $tmp="$Status.tmp"
 [IO.File]::WriteAllText($tmp,$data,$utf8)
 for($i=0;$i -lt 10;$i++){
  try { if([IO.File]::Exists($Status)){[IO.File]::Replace($tmp,$Status,"$Status.bak");Remove-Item -LiteralPath "$Status.bak" -Force -ErrorAction SilentlyContinue}else{[IO.File]::Move($tmp,$Status)};return }catch{Start-Sleep -Milliseconds 40}
 }
 throw 'Cannot write launcher status.'
}
function SafePath([string]$p) {
 if(!$p -or $p.Length -gt 220 -or $p -match '[\\:*?"<>|\x00-\x1f]' -or $p.StartsWith('/') -or ($p.Split('/') | Where-Object {$_ -eq '.' -or $_ -eq '..' -or !$_ -or $_ -match '[. ]$' -or $_ -match '^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])(\.|$)'})) {throw "Unsafe file path: $p"}
 return $p.Replace('/',[IO.Path]::DirectorySeparatorChar)
}
function HashOK($path,$entry){
 return ([IO.File]::Exists($path) -and (Get-Item -LiteralPath $path).Length -eq [long]$entry.size -and (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ieq [string]$entry.sha256)
}
function Active {
 $pointer=Join-Path $Root 'active.txt'
 if(Test-Path -LiteralPath $pointer){
  $v=[IO.File]::ReadAllText($pointer).Trim()
  if($v -match '^[0-9]+\.[0-9]+\.[0-9]+([\-][a-zA-Z0-9.-]+)?$'){
   $p=Join-Path (Join-Path $Root 'versions') $v
   if(Test-Path -LiteralPath (Join-Path $p '.installed.json')){return $p}
  }
 }
 return $null
}
function LocalManifest($p){return (Get-Content -LiteralPath (Join-Path $p '.installed.json') -Raw -Encoding UTF8 | ConvertFrom-Json)}
function TestManifest($m){
 if($m.schema -ne 1 -or [string]$m.version -notmatch '^[0-9]+\.[0-9]+\.[0-9]+([\-][a-zA-Z0-9.-]+)?$' -or !$m.files -or $m.files.Count -gt 100000){throw 'Invalid game manifest.'}
 $seen=@{}; $found=$false
 $null=SafePath ([string]$m.entrypoint)
 foreach($f in $m.files){
  $p=SafePath ([string]$f.path)
  if($p -ieq '.installed.json' -or $seen.ContainsKey($p) -or [string]$f.sha256 -notmatch '^[a-fA-F0-9]{64}$' -or [string]$f.asset -notmatch '^[a-fA-F0-9]{64}\.bin$' -or [string]$f.asset -ine ($f.sha256+'.bin') -or [long]$f.size -lt 0 -or [long]$f.size -ge 2147483648){throw "Invalid file record: $p"}
  $seen[$p]=$true
  if([string]$f.path -ieq [string]$m.entrypoint){$found=$true}
 }
 if(!$found -or [string]$m.entrypoint -cne 'ASTRALIS.exe'){throw 'Invalid game executable.'}
}
function GetManifest {
 if($FixtureDirectory){return (Get-Content -LiteralPath (Join-Path $FixtureDirectory 'game-manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json)}
 try {return (Invoke-RestMethod -Uri ($base+'game-manifest.json') -TimeoutSec 30 -UserAgent 'ASTRALIS-Launcher/0.1')}
 catch {
  if($_.Exception.Response -and [int]$_.Exception.Response.StatusCode -eq 404){return $null}
  throw
 }
}
function ShortText($value,$length=1800){
 $s=[string]$value
 if($s.Length -gt $length){$s=$s.Substring(0,$length)}
 return $s
}
function Download-Asset([string]$url,[string]$target,[long]$expected,[long]$completed,[long]$all,[string]$title){
 $request=[Net.HttpWebRequest]::Create($url)
 $request.UserAgent='ASTRALIS-Launcher/0.3';$request.Timeout=30000;$request.ReadWriteTimeout=60000;$request.AllowAutoRedirect=$true
 $response=$null;$stream=$null;$file=$null
 $watch=[Diagnostics.Stopwatch]::StartNew();$last=0.0;$bytes=[long]0
 try{
  $response=$request.GetResponse()
  if($response.ResponseUri.Scheme -ne 'https'){throw 'Insecure download redirect.'}
  if($response.ContentLength -ge 0 -and $response.ContentLength -ne $expected){throw 'Unexpected download length.'}
  $stream=$response.GetResponseStream()
  $file=[IO.File]::Open($target,[IO.FileMode]::Create,[IO.FileAccess]::Write,[IO.FileShare]::None)
  $buffer=New-Object byte[] 131072
  $script:phase='download';$script:total=$all
  while(($read=$stream.Read($buffer,0,$buffer.Length)) -gt 0){
   $bytes+=$read;if($bytes -gt $expected){throw 'Download exceeds expected size.'}
   $file.Write($buffer,0,$read)
   if($LimitMB -gt 0){$delay=($bytes/($LimitMB*1MB))-$watch.Elapsed.TotalSeconds;if($delay -gt 0){Start-Sleep -Milliseconds ([int][Math]::Min(2000,[Math]::Ceiling($delay*1000)))}}
   $elapsed=$watch.Elapsed.TotalSeconds
   if($elapsed-$last -ge .25 -or $bytes -eq $expected){
    $last=$elapsed;$script:received=$completed+$bytes
    $script:rate=[long]($bytes/[Math]::Max(.01,$elapsed))
    $script:eta=if($script:rate -gt 0){[long][Math]::Ceiling([Math]::Max(0,$all-$script:received)/$script:rate)}else{-1}
    $p=if($all -gt 0){[int][Math]::Min(99,[Math]::Floor(100*$script:received/$all))}else{0}
    Report 'busy' $p $title ("Downloaded "+[Math]::Round($script:received/1MB,2)+" / "+[Math]::Round($all/1MB,2)+" MB")
   }
  }
  if($bytes -ne $expected){throw 'Incomplete download.'}
  $script:received=$completed+$bytes
 }finally{if($file){$file.Dispose()};if($stream){$stream.Dispose()};if($response){$response.Dispose()}}
}
function FindLauncher {
 if(!$LauncherVersion -or $FixtureDirectory){return $null}
 $releases=Invoke-RestMethod -Uri 'https://api.github.com/repos/IstikFramer/ASTRALIS/releases?per_page=30' -UserAgent 'ASTRALIS-Launcher/0.2' -TimeoutSec 15
 $best=$null;$latest=$null
 foreach($release in $releases){
  if($release.draft -or $release.prerelease -or $release.tag_name -notmatch '^launcher-v([0-9]+\.[0-9]+\.[0-9]+)$'){continue}
  $version=[version]$Matches[1]
  if(!$latest -or $version -gt $latest.version){$latest=@{version=$version;title=$release.name;body=$release.body}}
  if($version -le [version]$LauncherVersion){continue}
  $asset=$release.assets | Where-Object {$_.name -ceq 'ASTRALIS_Launcher_Setup.exe'} | Select-Object -First 1
  if(!$asset -or [string]$asset.digest -notmatch '^sha256:[a-fA-F0-9]{64}$' -or [long]$asset.size -le 0 -or [long]$asset.size -gt 524288000){continue}
  if(!$best -or $version -gt $best.version){$best=@{version=$version;tag=$release.tag_name;asset=$asset;notes=$release.body}}
 }
 if($latest){$script:newsTitle=ShortText $latest.title 150;$script:newsNotes=ShortText $latest.body}
 return $best
}
$stage=$null
$mutex=$null
$locked=$false
try {
 $Root=[IO.Path]::GetFullPath($Root)
 $null=New-Item -ItemType Directory -Force -Path $Root,(Split-Path -Parent $Status)
 $mutex=New-Object Threading.Mutex($false,'Local\ASTRALIS_GameUpdater_v1')
 try{$locked=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$locked=$true}
 if(!$locked){throw 'Another update is already running.'}
 $active=Active
 $script:installedGame=if($active){[string](LocalManifest $active).version}else{''}
 $runningFile=Join-Path $Root 'running.pid'
 if($Mode -in @('Play','Install','LauncherInstall') -and (Test-Path -LiteralPath $runningFile)){
  $oldPid=0
  if([int]::TryParse(([IO.File]::ReadAllText($runningFile).Trim()),[ref]$oldPid) -and $oldPid -gt 0){
   $running=Get-Process -Id $oldPid -ErrorAction SilentlyContinue
   if($running -and $running.Path -and $running.Path.StartsWith((Join-Path $Root 'versions')+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Close the game before updating or launching it again.'}
  }
 }
 if($Mode -in @('Check','Poll','LauncherInstall')){
  try{
   $release=FindLauncher
   if($release){$script:launcherAvailable=$release.version.ToString();$script:updateNotes=ShortText $release.notes;$script:updateSize=[long]$release.asset.size}else{$script:launcherAvailable=''}
  }catch{if($Mode -eq 'LauncherInstall'){throw};$script:launcherAvailable='?'}
 }
 if($Mode -eq 'LauncherInstall'){
  if(!$release){throw 'No newer verified launcher release found.'}
  Report 'busy' 0 'UPDATING LAUNCHER' 'Downloading launcher installer...'
  $download=Join-Path (Split-Path -Parent $Status) ('launcher-'+$release.version+'.exe')
  $tmpDownload=$download+'.part'
  $url='https://github.com/IstikFramer/ASTRALIS/releases/download/'+$release.tag+'/ASTRALIS_Launcher_Setup.exe'
  Download-Asset $url $tmpDownload ([long]$release.asset.size) 0 ([long]$release.asset.size) 'UPDATING LAUNCHER'
  $script:phase='verify';$script:rate=0;$script:eta=0
  Report 'busy' 99 'VERIFYING' 'Checking SHA-256...'
  $hash=(Get-FileHash -LiteralPath $tmpDownload -Algorithm SHA256).Hash
  if($hash -ine $release.asset.digest.Substring(7) -or (Get-Item -LiteralPath $tmpDownload).Length -ne $release.asset.size){Remove-Item -LiteralPath $tmpDownload -Force;throw 'Launcher download integrity check failed.'}
  Move-Item -LiteralPath $tmpDownload -Destination $download -Force
  $script:phase='restart'
  Report 'launcher_restart' 100 'LAUNCHER UPDATE READY' $download
  exit 0
 }
 if($Mode -eq 'Play'){
  if(!$active){throw 'Game is not installed.'}
  $local=LocalManifest $active;TestManifest $local
  $exe=Join-Path $active (SafePath $local.entrypoint)
  $entry=$local.files | Where-Object {$_.path -ieq $local.entrypoint} | Select-Object -First 1
  if(!(HashOK $exe $entry)){throw 'Game executable is damaged. Run repair.'}
  $running=Start-Process -FilePath $exe -WorkingDirectory $active -ArgumentList @('-astralis-lang',$Language) -PassThru
  if($running.WaitForExit(700)){throw ('Game exited during startup (code '+$running.ExitCode+'). See Unity Player.log.')}
  [IO.File]::WriteAllText((Join-Path $Root 'running.pid'),[string]$running.Id,$utf8)
  Report 'ready' 100 'GAME READY' ('Version '+$local.version)
  exit 0
 }
 Report 'busy' 0 'CONNECTING' 'Checking the release channel...'
 $m=GetManifest
 $script:gameVersion=if($m){[string]$m.version}else{''}
 if(!$m){
  if($active){$local=LocalManifest $active;Report 'ready' 100 'PLAY' ('Installed '+$local.version+' | Offline release channel')}
  else{Report 'unreleased' 0 'AWAITING GAME RELEASE' 'Launcher online. The first civilization build is not published yet.'}
  exit 0
 }
 TestManifest $m
 if($Mode -eq 'Poll' -and $active -and (LocalManifest $active).version -eq $m.version){
  Report 'ready' 100 'PLAY' ('Installed '+$m.version+' | Up to date')
  exit 0
 }
 $total=[long]0
 $needed=[long]0
 $n=0
 foreach($f in $m.files){
  $total += [long]$f.size
  if(!$active -or !(HashOK (Join-Path $active (SafePath $f.path)) $f)){$needed += [long]$f.size;$n++}
 }
 if($Mode -in @('Check','Poll')){
  if($active -and $n -eq 0 -and (LocalManifest $active).version -eq $m.version){Report 'ready' 100 'PLAY' ('Installed '+$m.version+' | Verified');exit 0}
  $state=if($active){'update'}else{'install'}
  Report $state 0 'UPDATE AVAILABLE' ('Version '+$m.version+' | Download '+[Math]::Round($needed/1MB,2)+' MB')
  exit 0
 }
 $driveRoot=[IO.Path]::GetPathRoot($Root)
 $drive=New-Object IO.DriveInfo($driveRoot)
 if($drive.AvailableFreeSpace -lt ($total+128MB)){throw ('Insufficient disk space. Installation requires '+[Math]::Ceiling(($total+128MB)/1MB)+' MB free.')}
 $versions=Join-Path $Root 'versions';$null=New-Item -ItemType Directory -Force -Path $versions
 $stage=Join-Path $versions ('.stage-'+[Guid]::NewGuid().ToString('N'))
 $null=New-Item -ItemType Directory -Path $stage
 $done=[long]0;$networkDone=[long]0;$idx=0
 foreach($f in $m.files){
  $rel=SafePath $f.path
  $target=Join-Path $stage $rel
  $null=New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target)
  $pct=if($total -gt 0){[int](95*$done/$total)}else{0}
  $idx++
  Report 'busy' $pct 'INSTALLING' ("File $idx / "+$m.files.Count+" | "+$f.path)
  if($active -and (HashOK (Join-Path $active $rel) $f)){Copy-Item -LiteralPath (Join-Path $active $rel) -Destination $target}
  else{
   if($FixtureDirectory){Copy-Item -LiteralPath (Join-Path $FixtureDirectory $f.asset) -Destination $target}
   else{
    $ok=$false
    for($attempt=0;$attempt -lt 3;$attempt++){
     try{Download-Asset ($base+$f.asset) $target ([long]$f.size) $networkDone $needed 'DOWNLOADING GAME';if(HashOK $target $f){$ok=$true;$networkDone += [long]$f.size;break}}catch{if($attempt -eq 2){throw}}
     Start-Sleep -Seconds 1
    }
    if(!$ok){throw "Hash check failed: $rel"}
   }
  }
  if(!(HashOK $target $f)){throw "Hash check failed: $rel"}
  $done += [long]$f.size
 }
 [IO.File]::WriteAllText((Join-Path $stage '.installed.json'),($m | ConvertTo-Json -Depth 8),$utf8)
 $dest=Join-Path $versions $m.version
 $backup=$null
 if(Test-Path -LiteralPath $dest){$backup=Join-Path $versions ('.backup-'+[Guid]::NewGuid().ToString('N'));Move-Item -LiteralPath $dest -Destination $backup}
 try{
  Move-Item -LiteralPath $stage -Destination $dest
  $stage=$null
  $pointer=Join-Path $Root 'active.txt';$tmp="$pointer.tmp"
  [IO.File]::WriteAllText($tmp,[string]$m.version,$utf8)
  if([IO.File]::Exists($pointer)){[IO.File]::Replace($tmp,$pointer,"$pointer.bak");Remove-Item -LiteralPath "$pointer.bak" -Force -ErrorAction SilentlyContinue}else{[IO.File]::Move($tmp,$pointer)}
 }catch{
  if($backup -and (Test-Path -LiteralPath $backup)){
   if(Test-Path -LiteralPath $dest){Remove-Item -LiteralPath $dest -Recurse -Force}
   Move-Item -LiteralPath $backup -Destination $dest
  }
  throw
 }
 if($backup){Remove-Item -LiteralPath $backup -Recurse -Force -ErrorAction SilentlyContinue}
 $script:installedGame=[string]$m.version
 $script:phase='complete';$script:rate=0;$script:eta=0
 Report 'ready' 100 'PLAY' ('Installed '+$m.version+' | Verified')
 exit 0
}catch{
 $message=$_.Exception.Message
 [Console]::Error.WriteLine(($message+" | "+$_.ScriptStackTrace))
 if($stage -and (Test-Path -LiteralPath $stage)){Remove-Item -LiteralPath $stage -Recurse -Force -ErrorAction SilentlyContinue}
 try{Report 'error' 0 'OPERATION FAILED' $message}catch{}
 exit 1
}finally{
 if($mutex){if($locked){$mutex.ReleaseMutex()};$mutex.Dispose()}
}

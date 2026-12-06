$ErrorActionPreference='Stop'
$root=Join-Path $env:RUNNER_TEMP ('AstralisLaunch-'+[Guid]::NewGuid().ToString('N'))
$source=Join-Path $root 'source'
$fixture=Join-Path $root 'fixture'
$install=Join-Path $root 'install'
$status=Join-Path $root 'status.txt'
$project=Split-Path -Parent $PSScriptRoot
$updater=Join-Path $project 'launcher/updater.ps1'
$pack=Join-Path $project 'scripts/New-GameRelease.ps1'
function Assert($condition,$message){if(!$condition){throw $message}}
function Run($mode,$expected,$success=$true){
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $updater -Mode $mode -Root $install -Status $status -FixtureDirectory $fixture -Language en
 $code=$LASTEXITCODE
 $lines=@(Get-Content -LiteralPath $status -Encoding UTF8)
 $lines | Write-Host
 Assert (($code -eq 0) -eq $success) "Unexpected updater exit $code"
 Assert ($lines[0] -eq $expected) "Unexpected status $($lines[0])"
}
$gameProcess=$null
try{
 $null=New-Item -ItemType Directory -Force -Path $source
 Add-Type -TypeDefinition @'
using System;
using System.IO;
using System.Threading;
public class LaunchFixture {
 public static int Main(string[] args) {
  if(File.Exists("exit-now.txt"))return 42;
  File.WriteAllText("launch-proof.txt",String.Join(" ",args));
  Thread.Sleep(20000);
  return 0;
 }
}
'@ -Language CSharp -OutputAssembly (Join-Path $source 'ASTRALIS.exe') -OutputType WindowsApplication
 & $pack -GameDirectory $source -OutputDirectory $fixture -Version '0.1.0'
 Run Check install
 Run Install ready
 Run Play ready
 $pidValue=[int](Get-Content -LiteralPath (Join-Path $install 'running.pid') -Raw)
 $gameProcess=Get-Process -Id $pidValue
 $active=Join-Path $install 'versions/0.1.0'
 for($i=0;$i -lt 20 -and !(Test-Path -LiteralPath (Join-Path $active 'launch-proof.txt'));$i++){Start-Sleep -Milliseconds 100}
 Assert ((Get-Content -LiteralPath (Join-Path $active 'launch-proof.txt') -Raw) -eq '-astralis-lang en') 'Language or game working directory not passed'
 Run Play error $false
 Run Install error $false
 Stop-Process -Id $pidValue -Force
 $gameProcess.WaitForExit()
 [IO.File]::WriteAllText((Join-Path $active 'exit-now.txt'),'test early exit')
 Run Play error $false
 Assert ((Get-Content -LiteralPath $status -Raw) -match 'code 42') 'Startup exit code not reported'
 Write-Host 'PASS: installed executable launches, receives language, duplicate launch and updates are blocked, early exit is reported.'
}finally{
 if($gameProcess -and !$gameProcess.HasExited){Stop-Process -Id $gameProcess.Id -Force -ErrorAction SilentlyContinue}
 Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue
}
exit 0

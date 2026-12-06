$ErrorActionPreference='Stop'
$root=Join-Path ([IO.Path]::GetTempPath()) ('astralis-test-'+[Guid]::NewGuid().ToString('N'))
$source=Join-Path $root 'source'
$fixture=Join-Path $root 'fixture'
$install=Join-Path $root 'install'
$status=Join-Path $root 'status.txt'
$project=Split-Path -Parent $PSScriptRoot
$updater=Join-Path $project 'launcher/updater.ps1'
$pack=Join-Path $project 'scripts/New-GameRelease.ps1'
function Assert($condition,$message){if(!$condition){throw $message}}
function Run($mode,$expected,$success=$true){
 & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $updater -Mode $mode -Root $install -Status $status -FixtureDirectory $fixture
 $code=$LASTEXITCODE
 Write-Host ("Mode $mode | Expected $expected | Exit $code")
 if(Test-Path -LiteralPath $status){Get-Content -LiteralPath $status | Write-Host}
 Assert (($code -eq 0) -eq $success) "Unexpected updater exit: $code"
 Assert ((Get-Content -LiteralPath $status)[0] -eq $expected) "Unexpected status: $(Get-Content -LiteralPath $status -Raw)"
}
try{
 $null=New-Item -ItemType Directory -Force -Path $source
 [IO.File]::WriteAllText((Join-Path $source 'ASTRALIS.exe'),'fixture executable bytes; never launched')
 [IO.File]::WriteAllText((Join-Path $source 'data.txt'),'first version')
 & $pack -GameDirectory $source -OutputDirectory $fixture -Version '0.1.0'
 Run Check install
 $lines=@(Get-Content -LiteralPath $status -Encoding UTF8)
 Assert ($lines[14] -eq '0.1.0' -and !$lines[15]) 'Available game version not reported correctly'
 Run Install ready
 $lines=@(Get-Content -LiteralPath $status -Encoding UTF8)
 Assert ($lines[14] -eq '0.1.0' -and $lines[15] -eq '0.1.0') 'Installed game version not reported correctly'
 Assert ((Get-Content (Join-Path $install 'active.txt') -Raw) -eq '0.1.0') 'Initial activation failed'
 Run Check ready
 Run Poll ready
 [IO.File]::WriteAllText((Join-Path $source 'data.txt'),'second version')
 & $pack -GameDirectory $source -OutputDirectory $fixture -Version '0.1.1'
 $m=Get-Content (Join-Path $fixture 'game-manifest.json') -Raw|ConvertFrom-Json
 $unchanged=$m.files|Where-Object {$_.path -eq 'ASTRALIS.exe'}
 Remove-Item -LiteralPath (Join-Path $fixture $unchanged.asset)
 Run Poll update
 Run Check update
 Run Install ready
 Assert ((Get-Content (Join-Path $install 'versions/0.1.1/data.txt') -Raw) -eq 'second version') 'Incremental install failed'
 Assert ((Get-Content (Join-Path $install 'active.txt') -Raw) -eq '0.1.1') 'Update activation failed'
 [IO.File]::WriteAllText((Join-Path $source 'data.txt'),'third version')
 & $pack -GameDirectory $source -OutputDirectory $fixture -Version '0.1.2'
 $m=Get-Content (Join-Path $fixture 'game-manifest.json') -Raw|ConvertFrom-Json
 $changed=$m.files|Where-Object {$_.path -eq 'data.txt'}
 [IO.File]::WriteAllText((Join-Path $fixture $changed.asset),'tampered')
 Run Install error $false
 Assert ((Get-Content (Join-Path $install 'active.txt') -Raw) -eq '0.1.1') 'Failed update changed active game'
 $m.files[0].path='../escape.exe'
 $m|ConvertTo-Json -Depth 8|Set-Content (Join-Path $fixture 'game-manifest.json') -Encoding UTF8
 Run Check error $false
 Write-Host 'PASS: fresh install, check, changed-file update, hash rejection, rollback, unsafe-path rejection.'
}finally{Remove-Item -LiteralPath $root -Recurse -Force -ErrorAction SilentlyContinue}
# All assertions succeeded. Do not propagate the intentional negative-test exit code.
exit 0

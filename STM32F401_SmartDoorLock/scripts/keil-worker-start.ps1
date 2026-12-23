param([Parameter(Mandatory=$true)][ValidatePattern('^[0-9a-f]{32}$')][string]$Session)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Dir = Join-Path $Root "build-console\sessions\$Session"
$Worker = Join-Path $PSScriptRoot 'keil-worker.ps1'
if (!(Test-Path -LiteralPath $Dir -PathType Container)) { throw 'Session directory missing' }
$Exe = Join-Path $PSHOME 'powershell.exe'
$LaunchArgs = '-NoProfile -NonInteractive -ExecutionPolicy RemoteSigned -File "{0}" -Session {1}' -f $Worker,$Session
$p = Start-Process -FilePath $Exe -ArgumentList $LaunchArgs -WindowStyle Hidden -PassThru -RedirectStandardOutput (Join-Path $Dir 'worker.stdout.log') -RedirectStandardError (Join-Path $Dir 'worker.stderr.log')
Write-Output "WORKER_LAUNCHED $($p.Id)"

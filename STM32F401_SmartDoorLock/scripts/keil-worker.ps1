param([Parameter(Mandatory=$true)][ValidatePattern('^[0-9a-f]{32}$')][string]$Session)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$ProjectDir = Join-Path $Root 'project'
$Project = Join-Path $ProjectDir 'stm32f041.uvprojx'
$Keil = 'C:\Keil_v5\UV4\UV4.exe'
$Hex = Join-Path $ProjectDir 'Objects\stm32f041.hex'
$Axf = Join-Path $ProjectDir 'Objects\stm32f041.axf'
$State = Join-Path $ProjectDir 'Objects\keil-build-state.json'
$Dir = Join-Path $Root "build-console\sessions\$Session"
$Utf8 = [System.Text.UTF8Encoding]::new($false)
function Put-Text([string]$Path,[string]$Value) { [IO.File]::WriteAllText($Path,$Value,$Utf8) }
function Put-Json([string]$Path,$Value) { Put-Text $Path ($Value | ConvertTo-Json -Depth 8 -Compress) }
function Decode-Log([string]$Path) {
    $b = [IO.File]::ReadAllBytes($Path)
    if ($b.Length -ge 2 -and $b[0] -eq 255 -and $b[1] -eq 254) { return [Text.Encoding]::Unicode.GetString($b) }
    if ($b.Length -ge 2 -and $b[0] -eq 254 -and $b[1] -eq 255) { return [Text.Encoding]::BigEndianUnicode.GetString($b) }
    try { $strict = [System.Text.UTF8Encoding]::new($false,$true); return $strict.GetString($b) }
    catch { return [Text.Encoding]::GetEncoding(54936).GetString($b) }
}
function Run-Build([string]$Job,[string]$Mode) {
    $total = [Diagnostics.Stopwatch]::StartNew()
    $stage = [Diagnostics.Stopwatch]::StartNew()
    $Log = Join-Path $Job 'keil.log'
    $r = [ordered]@{ schema=1; session=$Session; job=(Split-Path -Leaf $Job); mode=$Mode; ok=$false; unsafe=$false; error=$null; keil_exit=$null; target=$null; fresh=$false; errors=$null; warnings=$null; memory=$null; hex=$null; axf=$null; hex_size=$null; prepare_s=$null; keil_s=$null; verify_s=$null; worker_s=$null; keil_reported=$null }
    $process = $null
    try {
        Put-Text (Join-Path $Job 'phase.txt') 'prepare'
        if (!(Test-Path -LiteralPath $Keil -PathType Leaf)) { throw 'Keil executable missing' }
        if (Get-Process -Name UV4 -ErrorAction SilentlyContinue) { throw 'Close all Keil UV4 windows/processes before building' }
        $xml = New-Object System.Xml.XmlDocument
        $xml.Load($Project)
        $targets = @($xml.SelectNodes('/Project/Targets/Target'))
        if ($targets.Count -ne 1) { throw 'Expected exactly one Keil target' }
        $target = [string]$targets[0].TargetName
        if ([string]::IsNullOrWhiteSpace($target) -or $target.Contains('"')) { throw 'Invalid target name' }
        $r.target = $target
        $previous = $null
        if (Test-Path -LiteralPath $State -PathType Leaf) {
            try { $previous = Get-Content -LiteralPath $State -Raw -Encoding UTF8 | ConvertFrom-Json } catch { $previous = $null }
            Remove-Item -LiteralPath $State -Force
        }
        $old = [DateTime]::MinValue
        if (Test-Path -LiteralPath $Hex -PathType Leaf) { $old = (Get-Item -LiteralPath $Hex).LastWriteTimeUtc }
        $r.prepare_s = $stage.Elapsed.TotalSeconds
        $stage.Restart()
        Put-Text (Join-Path $Job 'phase.txt') 'compile'
        $start = [DateTime]::UtcNow
        $sw = if ($Mode -eq 'rebuild') { '-r' } else { '-b' }
        $arg = '{0} "{1}" -t"{2}" -j0 -o"{3}"' -f $sw,$Project,$target,$Log
        $process = Start-Process -FilePath $Keil -ArgumentList $arg -WorkingDirectory $ProjectDir -PassThru
        if (!$process.WaitForExit(300000)) {
            $r.unsafe = $true
            # Terminate only this build's process tree; require manual recovery regardless.
            & "$env:SystemRoot\System32\taskkill.exe" /PID $process.Id /T /F | Out-Null
            throw 'Keil timed out after 300s; confirm compiler processes stopped before recovery'
        }
        $r.keil_s = $stage.Elapsed.TotalSeconds
        $r.keil_exit = $process.ExitCode
        $stage.Restart()
        Put-Text (Join-Path $Job 'phase.txt') 'verify'
        if (!(Test-Path -LiteralPath $Log -PathType Leaf)) { throw 'Keil log missing' }
        $text = Decode-Log $Log
        $elapsed = [regex]::Match($text,'(?i)Build Time Elapsed:\s*(\d+:\d+:\d+)')
        if ($elapsed.Success) { $r.keil_reported = $elapsed.Groups[1].Value }
        $summaries = [regex]::Matches($text,'(?im)(\d+)\s+Error\(s\)\s*,\s*(\d+)\s+Warning\(s\)')
        if ($summaries.Count -gt 0) { $m = $summaries[$summaries.Count-1]; $r.errors = [int]$m.Groups[1].Value; $r.warnings = [int]$m.Groups[2].Value }
        if (($r.keil_exit -ne 0 -and $r.keil_exit -ne 1) -or $null -eq $r.errors -or $r.errors -ne 0) { throw 'Keil build failed or zero-error summary missing' }
        if (!(Test-Path -LiteralPath $Hex -PathType Leaf) -or !(Test-Path -LiteralPath $Axf -PathType Leaf)) { throw 'HEX or AXF missing' }
        $h = Get-Item -LiteralPath $Hex
        if ($h.Length -le 0 -or (Get-Item -LiteralPath $Axf).Length -le 0) { throw 'HEX or AXF empty' }
        $r.hex = (Get-FileHash -LiteralPath $Hex -Algorithm SHA256).Hash
        $r.axf = (Get-FileHash -LiteralPath $Axf -Algorithm SHA256).Hash
        $r.hex_size = $h.Length
        $r.fresh = ($h.LastWriteTimeUtc -gt $old -and $h.LastWriteTimeUtc -ge $start.AddSeconds(-2))
        if (!$r.fresh) {
            if ($Mode -eq 'rebuild' -or $text -match '(?im)^\s*(compiling|assembling|linking|fromelf|creating hex file)\b' -or $null -eq $previous -or $previous.target -ne $target -or $previous.hex -ne $r.hex -or $previous.axf -ne $r.axf) { throw 'Unverified unchanged output; run rebuild' }
        }
        $mm = [regex]::Match($text,'(?i)Program Size:\s*Code=(\d+)\s+RO-data=(\d+)\s+RW-data=(\d+)\s+ZI-data=(\d+)')
        if ($mm.Success) { $r.memory = @{code=[int]$mm.Groups[1].Value; ro=[int]$mm.Groups[2].Value; rw=[int]$mm.Groups[3].Value; zi=[int]$mm.Groups[4].Value} }
        elseif (!$r.fresh -and $null -ne $previous) { $r.memory = $previous.memory }
        Put-Json $State @{target=$target;hex=$r.hex;axf=$r.axf;memory=$r.memory}
        $r.verify_s = $stage.Elapsed.TotalSeconds
        $r.ok = $true
    } catch {
        $r.error = "Line $($_.InvocationInfo.ScriptLineNumber): $($_.Exception.Message)"
        if ($null -ne $process -and !$process.HasExited) { $r.unsafe = $true }
    } finally {
        $r.worker_s = $total.Elapsed.TotalSeconds
        if ($null -ne $process) { $process.Dispose() }
    }
    Put-Json (Join-Path $Job 'result.json') $r
    Put-Text (Join-Path $Job 'done.txt') 'done'
    return $r.unsafe
}
$lock = $null
try {
    # Windows-local lock, independent of Parallels shared-file locking semantics.
    $local = Join-Path $env:LOCALAPPDATA 'SmartLockBuildWorker'
    [IO.Directory]::CreateDirectory($local) | Out-Null
    $sha = [Security.Cryptography.SHA256]::Create()
    $key = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($Project.ToLowerInvariant()))).Replace('-','')
    $sha.Dispose()
    $lock = [IO.File]::Open((Join-Path $local "$key.lock"),[IO.FileMode]::OpenOrCreate,[IO.FileAccess]::ReadWrite,[IO.FileShare]::None)
    Put-Text (Join-Path $Dir 'ready.txt') $Session
    $idle = [Diagnostics.Stopwatch]::StartNew()
    $beat = [Diagnostics.Stopwatch]::StartNew()
    $jobs = Join-Path $Dir 'jobs'
    while ($idle.Elapsed.TotalMinutes -lt 30) {
        if ($beat.ElapsedMilliseconds -ge 1000 -or !(Test-Path -LiteralPath (Join-Path $Dir 'heartbeat.txt'))) {
            Put-Text (Join-Path $Dir 'heartbeat.txt') ([DateTime]::UtcNow.ToString('o')); $beat.Restart()
        }
        if (Test-Path -LiteralPath (Join-Path $Dir 'stop.txt')) { break }
        foreach ($j in @(Get-ChildItem -LiteralPath $jobs -Directory)) {
            $req = Join-Path $j.FullName 'request.json'
            $started = Join-Path $j.FullName 'started.txt'
            if (!(Test-Path -LiteralPath $req) -or (Test-Path -LiteralPath $started)) { continue }
            $q = Get-Content -LiteralPath $req -Raw | ConvertFrom-Json
            if ($q.session -ne $Session -or $q.job -ne $j.Name -or $j.Name -notmatch '^[0-9a-f]{32}$' -or $q.mode -notin @('build','rebuild')) { throw 'Invalid request' }
            Put-Text $started 'started'
            $unsafe = Run-Build $j.FullName $q.mode
            $idle.Restart()
            Put-Text (Join-Path $Dir 'heartbeat.txt') ([DateTime]::UtcNow.ToString('o'))
            if ($unsafe) { throw 'Unsafe build timeout; manual recovery required' }
        }
        Start-Sleep -Milliseconds 200
    }
} catch {
    Put-Text (Join-Path $Dir 'worker-error.txt') $_.Exception.Message
} finally {
    if ($null -ne $lock) { $lock.Dispose() }
    Put-Text (Join-Path $Dir 'stopped.txt') 'stopped'
}

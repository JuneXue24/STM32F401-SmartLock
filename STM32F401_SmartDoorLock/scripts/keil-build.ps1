param(
    [ValidateSet('build', 'rebuild')]
    [string]$Mode = 'build'
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$Keil = 'C:\Keil_v5\UV4\UV4.exe'
$ProjectDir = Join-Path (Split-Path -Parent $PSScriptRoot) 'project'
$Project = Join-Path $ProjectDir 'stm32f041.uvprojx'
$Log = Join-Path $ProjectDir 'keil-build.log'
$Hex = Join-Path $ProjectDir 'Objects\stm32f041.hex'
$Axf = Join-Path $ProjectDir 'Objects\stm32f041.axf'
$State = Join-Path $ProjectDir 'Objects\keil-build-state.json'

try {
    if (!(Test-Path -LiteralPath $Keil -PathType Leaf)) {
        throw 'Keil executable not found'
    }
    if (!(Test-Path -LiteralPath $Project -PathType Leaf)) {
        throw 'Keil project not found'
    }

    $Xml = New-Object System.Xml.XmlDocument
    $Xml.Load($Project)
    $Targets = @($Xml.SelectNodes('/Project/Targets/Target'))
    if ($Targets.Count -ne 1) {
        throw 'Expected exactly one Keil build target. Inspect project targets.'
    }
    $Target = [string]$Targets[0].TargetName
    if ([string]::IsNullOrWhiteSpace($Target)) {
        throw 'Target name is empty'
    }
    Write-Output "[INFO] Target: $Target"

    # Remember the last verified output pair, then invalidate the receipt.
    # A failed build must never leave a valid receipt for an unchanged HEX.
    $Previous = $null
    if (Test-Path -LiteralPath $State -PathType Leaf) {
        try {
            $Previous = Get-Content -LiteralPath $State -Raw | ConvertFrom-Json
        } catch {
            $Previous = $null
        }
        Remove-Item -LiteralPath $State -Force
    }

    $OldTime = [DateTime]::MinValue
    if (Test-Path -LiteralPath $Hex -PathType Leaf) {
        $OldTime = (Get-Item -LiteralPath $Hex).LastWriteTimeUtc
    }
    if (Test-Path -LiteralPath $Log) {
        Remove-Item -LiteralPath $Log -Force
    }

    $StartTime = [DateTime]::UtcNow
    $Switch = if ($Mode -eq 'rebuild') { '-r' } else { '-b' }
    $Arguments = '{0} "{1}" -t"{2}" -j0 -o"{3}"' -f $Switch, $Project, $Target, $Log
    $ProcessParams = @{
        FilePath = $Keil
        ArgumentList = $Arguments
        WorkingDirectory = $ProjectDir
        Wait = $true
        PassThru = $true
    }
    Write-Output "[INFO] Starting Keil $Mode"
    $Process = Start-Process @ProcessParams
    $Result = $Process.ExitCode
    Write-Output "[INFO] Keil exit code: $Result"

    if (!(Test-Path -LiteralPath $Log -PathType Leaf)) {
        throw 'Build log not generated'
    }
    Write-Output '[INFO] Full build log saved to project/keil-build.log'
    if ($Result -ne 0 -and $Result -ne 1) {
        throw 'Keil build failed'
    }
    $LogText = Get-Content -LiteralPath $Log -Raw
    if ($LogText -notmatch '(?<!\d)0\s+Error\(s\)') {
        throw 'Zero-error build summary not found'
    }
    if (!(Test-Path -LiteralPath $Hex -PathType Leaf)) {
        throw 'HEX file not found'
    }
    $NewHex = Get-Item -LiteralPath $Hex
    if ($NewHex.Length -le 0) {
        throw 'HEX file is empty'
    }
    if (!(Test-Path -LiteralPath $Axf -PathType Leaf) -or (Get-Item -LiteralPath $Axf).Length -le 0) {
        throw 'AXF file not found or empty'
    }
    $HexHash = (Get-FileHash -LiteralPath $Hex -Algorithm SHA256).Hash
    $AxfHash = (Get-FileHash -LiteralPath $Axf -Algorithm SHA256).Hash
    $Fresh = ($NewHex.LastWriteTimeUtc -gt $OldTime -and
              $NewHex.LastWriteTimeUtc -ge $StartTime.AddSeconds(-2))
    if (!$Fresh) {
        if ($Mode -eq 'rebuild') {
            throw 'Rebuild did not regenerate HEX'
        }
        # A no-op incremental build may legitimately retain the old timestamp.
        # Only trust an unchanged output pair previously verified by this script,
        # and only when the current log contains no compile/link/HEX activity.
        if ($LogText -match '(?im)^\s*(compiling|assembling|linking|fromelf|creating hex file)\b' -or
            $null -eq $Previous -or
            $Previous.target -ne $Target -or
            $Previous.hex -ne $HexHash -or
            $Previous.axf -ne $AxfHash) {
            throw 'HEX not regenerated or no verified no-op output. Run rebuild before flashing.'
        }
        Write-Output '[INFO] Incremental build up to date; verified existing HEX and AXF'
    } else {
        Write-Output '[INFO] New HEX verified'
    }
    @{target = $Target; hex = $HexHash; axf = $AxfHash} |
        ConvertTo-Json -Compress | Set-Content -LiteralPath $State -Encoding ASCII
    Write-Output "[INFO] HEX size: $($NewHex.Length) bytes"
    Write-Output 'KEIL_BUILD_OK'
    exit 0
} catch {
    Write-Output ('[ERROR] ' + $_.Exception.Message)
    Write-Output ('[ERROR] Line: ' + $_.InvocationInfo.ScriptLineNumber)
    Write-Output ('[ERROR] Command: ' + $_.InvocationInfo.Line)
    Write-Output ('[ERROR] Target: ' + $_.TargetObject)
    Write-Output ('[ERROR] Category: ' + $_.CategoryInfo)
    Write-Output ('[ERROR] ErrorId: ' + $_.FullyQualifiedErrorId)
    exit 1
}

# Flash each board in units.csv, one after another.
#   .\flash.ps1               all units, in file order
#   .\flash.ps1 smith jones   only these ids
# For each unit: hold BOOTSEL (or both keys, if it already runs this firmware),
# plug the board in, and the right UF2 is copied to the RPI-RP2 drive. Unplug it when told, then plug in the next.
param([string[]]$Only)

$list = Join-Path $PSScriptRoot 'units.csv'
if (-not (Test-Path $list)) { $list = Join-Path $PSScriptRoot 'units.example.csv' }
Write-Host "Using $list"
$units = Get-Content $list -Encoding UTF8 |
    Where-Object { $_.Trim() -and -not $_.TrimStart().StartsWith('#') } |
    ForEach-Object {
        $f = $_.Split(',')
        $owner = "$($f[1])".Trim()
        if (-not $owner) { $owner = 'no name' }
        [pscustomobject]@{ Id = $f[0].Trim(); Owner = $owner }
    }
if ($Only) { $units = $units | Where-Object { $Only -contains $_.Id } }

function Get-PicoDrive {
    Get-CimInstance Win32_LogicalDisk -Filter "VolumeName='RPI-RP2'" | Select-Object -First 1
}

foreach ($u in $units) {
    $uf2 = Join-Path $PSScriptRoot "build\0b-board-$($u.Id).uf2"
    if (-not (Test-Path $uf2)) { throw "Missing $uf2. Build the firmware first." }

    Write-Host "`nNext: $($u.Owner) [$($u.Id)]. Hold BOOTSEL (or both keys) and plug the board in..."
    while (-not ($drive = Get-PicoDrive)) { Start-Sleep -Milliseconds 500 }

    Copy-Item $uf2 "$($drive.DeviceID)\"
    Write-Host "Flashed $($u.Owner). Unplug the board."
    while (Get-PicoDrive) { Start-Sleep -Milliseconds 500 }
}
Write-Host "`nDone."

# Copies a whole SD card (every partition, every byte) into one image file.
# Read-only: the card is opened for reading only. Nothing is written to it.
# Needs an administrator PowerShell (Windows only lets admins read a whole disk).
#
#   .\backup-sd-card.ps1 -DiskNumber 5 -ExpectedSize 3963617280 -OutDir B:\Car_Head_Unit_Mod_Backups
#
# Find the disk number and size with:  Get-Disk | Where-Object BusType -eq USB
param(
    [Parameter(Mandatory)] [int]    $DiskNumber,
    [Parameter(Mandatory)] [long]   $ExpectedSize,
    [Parameter(Mandatory)] [string] $OutDir
)
$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$stamp = Get-Date -Format 'yyyy-MM-dd_HHmm'
$log   = Join-Path $OutDir "backup_$stamp.log"
function Log($m) { $line = "$(Get-Date -Format s)  $m"; Write-Host $line; Add-Content -Path $log -Value $line }

try {
    $disk = Get-Disk -Number $DiskNumber
    if ($disk.BusType -ne 'USB')        { throw "Disk $DiskNumber is not a USB disk ($($disk.BusType)). Stopping." }
    if ($disk.Size -ne $ExpectedSize)   { throw "Disk $DiskNumber is $($disk.Size) bytes, expected $ExpectedSize. Stopping." }
    Log "Disk $DiskNumber : $($disk.FriendlyName), $($disk.Size) bytes, $($disk.PartitionStyle)"

    $img = Join-Path $OutDir "sdcard_$stamp.img"
    $src = [IO.FileStream]::new("\\.\PhysicalDrive$DiskNumber", [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite, 4096)
    $dst = [IO.FileStream]::new($img, [IO.FileMode]::CreateNew, [IO.FileAccess]::Write, [IO.FileShare]::None, 4096)
    $sha = [Security.Cryptography.SHA256]::Create()
    $buf = New-Object byte[] (4MB)
    $done = [long]0
    while ($done -lt $ExpectedSize) {
        $want = [int][Math]::Min([long]$buf.Length, [long]($ExpectedSize - $done))
        $n = $src.Read($buf, 0, $want)
        if ($n -le 0) { throw "Card stopped returning data at byte $done." }
        $dst.Write($buf, 0, $n)
        [void]$sha.TransformBlock($buf, 0, $n, $null, 0)
        $done += $n
        if (($done % 256MB) -eq 0) { Log ("Copied {0:N0} MB of {1:N0} MB" -f ($done/1MB), ($ExpectedSize/1MB)) }
    }
    [void]$sha.TransformFinalBlock($buf, 0, 0)
    $src.Close(); $dst.Close()
    $hash = ($sha.Hash | ForEach-Object { $_.ToString('x2') }) -join ''
    Set-Content -Path "$img.sha256" -Value "$hash  $(Split-Path $img -Leaf)"
    Log "DONE  $img  ($done bytes)  SHA-256 $hash"
}
catch {
    Log "FAILED: $($_.Exception.Message)"
    exit 1
}

# Install only to a single USB-connected CardputerZero, never a network ADB target.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$adb = Join-Path $root 'build\adb-local\platform-tools\adb.exe'
if (-not (Test-Path -LiteralPath $adb)) { $adb = (Get-Command adb.exe).Source }
$package = Join-Path $root 'dist\betalight_0.2.0_arm64.deb'
$digest = (Get-FileHash -LiteralPath $package -Algorithm SHA256).Hash.ToLowerInvariant()

function Invoke-CardputerAdb {
    & $adb @args
    if ($LASTEXITCODE -ne 0) { throw "USB ADB command failed ($LASTEXITCODE)." }
}

$serial = (Invoke-CardputerAdb -d get-serialno).Trim()
if (!$serial -or $serial -eq 'unknown') { throw 'No USB device found.' }
$target = @('-s', $serial)
Invoke-CardputerAdb @target shell 'test "$(uname -m)" = aarch64 && test -d /usr/share/APPLaunch/applications && grep -Eqi "st7789|panel-mipi-dbid" /proc/fb && command -v dpkg'
$uid = (Invoke-CardputerAdb @target shell 'id -u').Trim()
$elevate = if ($uid -eq '0') { '' } else { 'sudo -n ' }
$folder = (Invoke-CardputerAdb @target shell 'mktemp -d /tmp/betalight.XXXXXXXX').Trim()
if ($folder -notmatch '^/tmp/betalight\.[a-zA-Z0-9]{8}$') { throw 'Invalid temporary path.' }
$remote = "$folder/betalight.deb"
try {
    Invoke-CardputerAdb @target push $package $remote
    $result = Invoke-CardputerAdb @target shell "sha256sum $remote"
    if (($result -split '\s+')[0] -ne $digest) { throw 'USB transfer checksum mismatch.' }
    Invoke-CardputerAdb @target shell "${elevate}dpkg -i $remote"
    Invoke-CardputerAdb @target shell 'cd /usr/share/APPLaunch && test -x bin/betalight && test -s share/images/betalight.png && grep -qx Exec=bin/betalight applications/betalight.desktop && dpkg-query -W betalight'
} finally {
    Invoke-CardputerAdb @target shell "rm -f $remote && rmdir $folder"
}

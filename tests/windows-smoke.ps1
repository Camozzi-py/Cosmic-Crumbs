# Exercise the built GUI in a temporary save directory. Run from the source tree.
param([string]$Exe = (Join-Path $PSScriptRoot '..\build\CosmicCrumbs.exe'))
$ErrorActionPreference = 'Stop'
$exePath = (Resolve-Path -LiteralPath $Exe).Path
if (Get-Process -Name CosmicCrumbs -ErrorAction SilentlyContinue) {
    throw 'Close the running bakery so this test can launch its isolated session.'
}
$profileDir = Join-Path ([IO.Path]::GetTempPath()) ('cosmic-crumbs-test-' + [Guid]::NewGuid())
$save = Join-Path $profileDir 'save.json'
$previous = $env:COSMIC_CRUMBS_SAVEDIR
$env:COSMIC_CRUMBS_SAVEDIR = $profileDir
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class CrumbTestWindow {
    [DllImport("user32.dll", SetLastError=true)]
    public static extern IntPtr SendMessageTimeout(IntPtr window, uint message,
        UIntPtr wParam, IntPtr lParam, uint flags, uint timeout, out UIntPtr result);
}
'@
function Send-GameMessage($Handle, [uint32]$Message, [uint32]$Key) {
    $reply = [UIntPtr]::Zero
    $ok = [CrumbTestWindow]::SendMessageTimeout($Handle,$Message,[UIntPtr]::new($Key),[IntPtr]::Zero,2,4000,[ref]$reply)
    if ($ok -eq [IntPtr]::Zero) { throw "Game window did not respond to message $Message" }
}
function Open-Bakery {
    $p = Start-Process -FilePath $exePath -PassThru
    try {
        $null = $p.WaitForInputIdle(10000)
        for ($i=0; $i -lt 60; $i++) {
            $p.Refresh()
            if ($p.MainWindowHandle -ne 0 -and $p.MainWindowTitle -eq 'Cosmic Crumbs') { return $p }
            if ($p.HasExited) { break }
            Start-Sleep -Milliseconds 100
        }
        throw 'The game window did not appear.'
    } catch { if (-not $p.HasExited) { $p.Kill() }; throw }
}
function Close-Bakery($p) {
    $null = $p.CloseMainWindow()
    if (-not $p.WaitForExit(10000) -or $p.ExitCode -ne 0) { throw 'The game did not exit cleanly.' }
}
$p = $null
try {
    $p = Open-Bakery
    for ($i=0; $i -lt 15; $i++) { Send-GameMessage $p.MainWindowHandle 0x100 0x20 }
    for ($i=0; $i -lt 7; $i++) { Send-GameMessage $p.MainWindowHandle 0x100 0x09 }
    Send-GameMessage $p.MainWindowHandle 0x100 0x0D
    Close-Bakery $p
    $state = Get-Content -Raw -LiteralPath $save | ConvertFrom-Json
    if ($state.clicks -ne 15 -or $state.owned[0] -ne 1) { throw 'Click / purchase / save failed.' }
    $p = Open-Bakery
    Send-GameMessage $p.MainWindowHandle 0x100 0x20
    Close-Bakery $p
    $state = Get-Content -Raw -LiteralPath $save | ConvertFrom-Json
    if ($state.clicks -ne 16 -or $state.owned[0] -ne 1) { throw 'Saved game did not resume.' }
    Write-Host 'Passed Windows launch, input, first purchase, autosave, close and reload.'
} finally {
    if ($p -and -not $p.HasExited) { $p.Kill(); $p.WaitForExit() }
    $env:COSMIC_CRUMBS_SAVEDIR = $previous
    if (Test-Path -LiteralPath $save) { Remove-Item -LiteralPath $save }
    if ((Test-Path -LiteralPath $profileDir) -and -not (Get-ChildItem -LiteralPath $profileDir)) {
        Remove-Item -LiteralPath $profileDir
    }
}

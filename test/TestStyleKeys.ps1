# Run with a complete WeaselDeployer installation. Leave the scheme page
# untouched, exercise the style list using its own HWND, then cancel.
param([Parameter(Mandatory)][string]$Exe)
$ErrorActionPreference = 'Stop'
if (Get-Process WeaselDeployer -ErrorAction SilentlyContinue) {
    throw 'Close the existing settings dialog first.'
}
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class StyleKeys {
    [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h, int id);
    [DllImport("user32.dll")] public static extern IntPtr SendMessageW(IntPtr h, int msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, int msg, IntPtr w, IntPtr l);
    [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern IntPtr SendMessageW(IntPtr h, int msg, IntPtr w, System.Text.StringBuilder l);
    public static int Number(IntPtr h) {
        var text = new System.Text.StringBuilder(32);
        SendMessageW(GetDlgItem(h, 1017), 0x0D, (IntPtr)text.Capacity, text);
        return int.Parse(text.ToString());
    }
    public static int Read(IntPtr h, int msg) {
        return (int)SendMessageW(h, msg, IntPtr.Zero, IntPtr.Zero);
    }
    public static void Key(IntPtr h, int vk) {
        SendMessageW(h, 0x100, (IntPtr)vk, (IntPtr)1);
        SendMessageW(h, 0x101, (IntPtr)vk, (IntPtr)1);
    }
}
'@
function Wait-DialogWithControl([int]$Id) {
    for ($i = 0; $i -lt 80; $i++) {
        $app.Refresh()
        if ($app.HasExited) { throw 'Deployer exited early.' }
        $h = $app.MainWindowHandle
        if ($h -ne [IntPtr]::Zero -and [StyleKeys]::GetDlgItem($h, $Id) -ne [IntPtr]::Zero) { return $h }
        Start-Sleep -Milliseconds 100
    }
    throw "Missing control $Id"
}
function Assert-Style([int]$Row, [int]$Index) {
    $actualRow = [StyleKeys]::Read($list, 0x188) # LB_GETCURSEL
    $actualValue = [StyleKeys]::Read($combo, 0x147) # CB_GETCURSEL
    if ($actualRow -ne $Row -or $actualValue -ne $Index) {
        throw "Expected row $Row choice $Index, got row $actualRow choice $actualValue"
    }
}
$app = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path -Parent $Exe) -PassThru
$dialog = [IntPtr]::Zero
try {
    $dialog = Wait-DialogWithControl 1000
    [void][StyleKeys]::PostMessageW($dialog, 0x111, [IntPtr]1, [IntPtr]::Zero)
    $dialog = Wait-DialogWithControl 1015
    $list = [StyleKeys]::GetDlgItem($dialog, 1015)
    $combo = [StyleKeys]::GetDlgItem($dialog, 1016)
    $themes = [StyleKeys]::GetDlgItem($dialog, 1004)
    $count = [StyleKeys]::Read($themes, 0x146)
    if ($count -lt 2) { throw 'Two themes are required.' }
    [void][StyleKeys]::SendMessageW($dialog, 0x28, $list, [IntPtr]1)
    $start = [StyleKeys]::Read($themes, 0x147)
    [StyleKeys]::Key($list, 0x27) # Right
    Assert-Style 0 (($start + 1) % $count)
    if ([StyleKeys]::Read($themes, 0x147) -eq $start) { throw 'Theme did not change' }
    [StyleKeys]::Key($list, 0x25) # Left
    Assert-Style 0 $start
    for ($i = 0; $i -lt $count; $i++) {
        [StyleKeys]::Key($list, 0x27)
        Assert-Style 0 (($start + $i + 1) % $count)
    }
    [StyleKeys]::Key($list, 0x28) # Down to dark scheme
    $dark = [StyleKeys]::Read($combo, 0x147)
    [StyleKeys]::Key($list, 0x27)
    Assert-Style 1 (($dark + 1) % $count)
    if ([StyleKeys]::Read($themes, 0x147) -ne $start) { throw 'Dark changed regular scheme' }
    [StyleKeys]::Key($list, 0x28) # Layout
    $layout = [StyleKeys]::Read($combo, 0x147)
    [StyleKeys]::Key($list, 0x25)
    Assert-Style 2 (($layout + 5) % 6)
    [StyleKeys]::Key($list, 0x27)
    Assert-Style 2 $layout
    1..5 | ForEach-Object { [StyleKeys]::Key($list, 0x28) }
    $toggle = [StyleKeys]::Read($combo, 0x147)
    [StyleKeys]::Key($list, 0x27)
    Assert-Style 7 (1 - $toggle)
    [StyleKeys]::Key($list, 0x27)
    Assert-Style 7 $toggle
    1..13 | ForEach-Object { [StyleKeys]::Key($list, 0x28) }
    $border = [StyleKeys]::Number($dialog)
    [StyleKeys]::Key($list, 0x27)
    if ([StyleKeys]::Number($dialog) -ne ($border + 1)) {
        throw 'Border width did not increase'
    }
    [StyleKeys]::Key($list, 0x25)
    if ([StyleKeys]::Number($dialog) -ne $border) {
        throw 'Border width did not return to baseline'
    }
    [StyleKeys]::Key($list, 0x26) # Up to free-text marker
    [StyleKeys]::Key($list, 0x25)
    if ([StyleKeys]::Read($list, 0x188) -ne 19) { throw 'Left changed the text row' }
    "Style keyboard navigation passed ($count themes)"
} finally {
    if ($dialog -ne [IntPtr]::Zero) { [void][StyleKeys]::PostMessageW($dialog, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) }
    if (!$app.WaitForExit(4000) -or $app.ExitCode -ne 0) { throw 'Settings did not close cleanly.' }
}

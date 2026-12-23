# Starts the packaged Lumo the way a person would, sends it a session and a
# request through lumo-hook, and fails if it exits or its interface has errors.
param([Parameter(Mandatory)][string]$Source, [switch]$Pictures)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type -Namespace Win -Name Mouse -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint flags, uint x, uint y, uint data, System.UIntPtr extra);
'@

function Show-Screen([string]$name) {
    if (-not $Pictures) { return }
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = [System.Drawing.Bitmap]::new($b.Width, $b.Height)
    [System.Drawing.Graphics]::FromImage($bmp).CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $m = [System.IO.MemoryStream]::new()
    $bmp.Save($m, [System.Drawing.Imaging.ImageFormat]::Jpeg)
    $text = [Convert]::ToBase64String($m.ToArray())
    Write-Host "PICTURE $name $($b.Width)x$($b.Height)"
    for ($i = 0; $i -lt $text.Length; $i += 2000) { Write-Host "P:$($text.Substring($i, [Math]::Min(2000, $text.Length - $i)))" }
}

function Click([int]$x, [int]$y) {
    [Win.Mouse]::SetCursorPos($x, $y) | Out-Null
    Start-Sleep -Milliseconds 400
    [Win.Mouse]::mouse_event(2, 0, 0, 0, [UIntPtr]::Zero)
    [Win.Mouse]::mouse_event(4, 0, 0, 0, [UIntPtr]::Zero)
}

function Send-Event([hashtable]$fields, [switch]$NoWait) {
    $file = New-TemporaryFile
    [System.IO.File]::WriteAllText($file, ($fields | ConvertTo-Json -Depth 8 -Compress))
    Start-Process -FilePath "$Source\bin\lumo-hook.exe" -ArgumentList $fields.hook_event_name -RedirectStandardInput $file -NoNewWindow -Wait:(-not $NoWait)
}

if ($Pictures) {
    # Lumo on the taskbar, in French.
    New-Item -Path 'HKCU:\Software\lumo\lumo\options' -Force | Out-Null
    Set-ItemProperty -Path 'HKCU:\Software\lumo\lumo\options' -Name roam -Value 'true'
    New-Item -Path 'HKCU:\Software\lumo\lumo\general' -Force | Out-Null
    Set-ItemProperty -Path 'HKCU:\Software\lumo\lumo\general' -Name language -Value 'fr'
}
# The tour stays closed: it would animate.
if (-not (Test-Path 'HKCU:\Software\lumo\lumo\options')) { New-Item -Path 'HKCU:\Software\lumo\lumo\options' -Force | Out-Null }
Set-ItemProperty -Path 'HKCU:\Software\lumo\lumo\options' -Name welcomed -Value 'true'
$log = Join-Path $env:RUNNER_TEMP 'lumo.log'
$env:QT_FORCE_STDERR_LOGGING = '1'
$env:QT_LOGGING_RULES = 'qt.scenegraph.time.renderloop.debug=true'   # a line for each frame drawn
function Get-Frames { @(Select-String -Path $log -Pattern 'syncAndRender: frame rendered').Count }
$lumo = Start-Process -FilePath "$Source\bin\lumo.exe" -RedirectStandardError $log -PassThru
Start-Sleep -Seconds 12
Show-Screen 'start'
$common = @{ session_id = 'smoke'; cwd = "$env:RUNNER_TEMP" }
Send-Event ($common + @{ hook_event_name = 'SessionStart' })
Send-Event ($common + @{ hook_event_name = 'UserPromptSubmit'; prompt = 'Fix the login page' })
# While Claude works, for hours, the small island must not redraw at the screen's full rate.
Start-Sleep -Seconds 4
$before = Get-Frames
Start-Sleep -Seconds 5
$rate = ((Get-Frames) - $before) / 5
Write-Host "Frames a second while a session works: $rate"
Send-Event ($common + @{ hook_event_name = 'PermissionRequest'; tool_name = 'Bash'; tool_input = @{ command = 'git push origin main'; description = 'Publish the branch' } }) -NoWait
Start-Sleep -Seconds 5
# Nor while a request waits for an answer, which can take hours too.
$before = Get-Frames
Start-Sleep -Seconds 8
$waiting = ((Get-Frames) - $before) / 8
Write-Host "Frames a second while a request waits: $waiting"
Show-Screen 'request'
if ($Pictures) {
    # Around the island and Settings, by their places on a 1024×768 screen.
    Click 682 380; Start-Sleep -Seconds 2                 # Deny
    Click 746 82; Start-Sleep -Seconds 2; Show-Screen 'tools'
    Click 771 33; Start-Sleep -Seconds 3
    Click 90 460; Start-Sleep -Seconds 6; Show-Screen 'updates'
}
$gone = $lumo.HasExited
if (-not $gone) { Stop-Process -Id $lumo.Id }
Start-Sleep -Seconds 1
$lines = @(Get-Content $log -ErrorAction SilentlyContinue | Where-Object { $_ -notmatch 'qt.scenegraph' })
$lines | Write-Host
if ($gone) { throw "lumo.exe exited after start with code $($lumo.ExitCode)" }
$bad = $lines | Where-Object { $_ -match 'ReferenceError|TypeError|is not a type|is not installed|Unable to assign|Binding loop' }
if ($rate -gt 25) { throw "The island redraws $rate times a second while a session works" }
if ($waiting -gt 35) { throw "The island redraws $waiting times a second while a request waits" }
if ($bad) { throw "The interface has errors:`n$($bad -join "`n")" }

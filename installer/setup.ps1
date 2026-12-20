# Installs, updates or uninstalls better-taskbar for the current user. No administrator rights needed.
param([switch]$Uninstall)
$ErrorActionPreference = 'Stop'

$dest = Join-Path $env:LOCALAPPDATA 'better-taskbar'
$link = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Startup\better-taskbar.lnk'
$files = 'better-taskbar.exe', 'better-taskbar.dll', 'setup.ps1', 'uninstall.cmd'
$session = [Diagnostics.Process]::GetCurrentProcess().SessionId

function Get-Mine($name) { @(Get-Process $name -ErrorAction SilentlyContinue | Where-Object SessionId -eq $session) }

# Closes the app and, if Explorer has the DLL loaded, restarts it so the file is released.
function Stop-App {
    Get-Mine 'better-taskbar' | ForEach-Object { Stop-Process -Id $_.Id -Force; [void]$_.WaitForExit(5000) }
    $loaded = @(Get-Mine 'explorer' | Where-Object { $_.Modules.ModuleName -contains 'better-taskbar.dll' })
    if (-not $loaded) { return }

    Write-Host 'Restarting Windows Explorer (the taskbar will disappear for a few seconds)...'
    $loaded | ForEach-Object { Stop-Process -Id $_.Id -Force; [void]$_.WaitForExit(5000) }
    for ($i = 0; $i -lt 50 -and -not (Get-Mine 'explorer'); $i++) { Start-Sleep -Milliseconds 200 }
    if (-not (Get-Mine 'explorer')) { Start-Process explorer.exe }
}

try {
    if ($Uninstall) {
        Stop-App
        # Only delete what the installer created.
        foreach ($path in @($link) + ($files + 'config.ini' | ForEach-Object { Join-Path $dest $_ })) {
            if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Force }
        }
        if ((Test-Path -LiteralPath $dest) -and -not (Get-ChildItem -LiteralPath $dest -Force)) { Remove-Item -LiteralPath $dest }
        Write-Host 'better-taskbar has been uninstalled.'
        exit 0
    }

    if ([Environment]::OSVersion.Version.Build -lt 22621 -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
        throw 'Windows 11 22H2 or later (x64) is required.'
    }
    foreach ($file in $files + 'config.ini') {
        if (-not (Test-Path -LiteralPath (Join-Path $PSScriptRoot $file))) { throw "$file is missing. Extract the whole ZIP before installing." }
    }

    Stop-App
    [void](New-Item -ItemType Directory -Force -Path $dest)
    foreach ($file in $files) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $dest -Force }
    $config = Join-Path $dest 'config.ini'
    if (-not (Test-Path -LiteralPath $config)) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'config.ini') -Destination $config } # kept when updating
    Get-ChildItem -LiteralPath $dest -File | Unblock-File

    $exe = Join-Path $dest 'better-taskbar.exe'
    $shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut($link)
    $shortcut.TargetPath = $exe
    $shortcut.WorkingDirectory = $dest
    $shortcut.Save()
    Start-Process -FilePath $exe

    Write-Host 'better-taskbar installed. It will start with Windows.'
    Write-Host "Settings: $config"
}
catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}

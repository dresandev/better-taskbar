# Instala, actualiza o desinstala better-taskbar para el usuario actual. No necesita administrador.
param([switch]$Uninstall)
$ErrorActionPreference = 'Stop'

$dest = Join-Path $env:LOCALAPPDATA 'better-taskbar'
$link = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Startup\better-taskbar.lnk'
$files = 'better-taskbar.exe', 'better-taskbar.dll', 'setup.ps1', 'uninstall.cmd'
$session = [Diagnostics.Process]::GetCurrentProcess().SessionId

function Get-Mine($name) { @(Get-Process $name -ErrorAction SilentlyContinue | Where-Object SessionId -eq $session) }

# Cierra el programa y, si Explorer tiene cargada la DLL, lo reinicia para que la suelte.
function Stop-App {
    Get-Mine 'better-taskbar' | ForEach-Object { Stop-Process -Id $_.Id -Force; [void]$_.WaitForExit(5000) }
    $loaded = @(Get-Mine 'explorer' | Where-Object { $_.Modules.ModuleName -contains 'better-taskbar.dll' })
    if (-not $loaded) { return }

    Write-Host 'Reiniciando el Explorador de Windows (la barra desaparecera unos segundos)...'
    $loaded | ForEach-Object { Stop-Process -Id $_.Id -Force; [void]$_.WaitForExit(5000) }
    for ($i = 0; $i -lt 50 -and -not (Get-Mine 'explorer'); $i++) { Start-Sleep -Milliseconds 200 }
    if (-not (Get-Mine 'explorer')) { Start-Process explorer.exe }
}

try {
    if ($Uninstall) {
        Stop-App
        # Solo se borra lo que puso el instalador.
        foreach ($path in @($link) + ($files + 'config.ini' | ForEach-Object { Join-Path $dest $_ })) {
            if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Force }
        }
        if ((Test-Path -LiteralPath $dest) -and -not (Get-ChildItem -LiteralPath $dest -Force)) { Remove-Item -LiteralPath $dest }
        Write-Host 'better-taskbar se ha desinstalado.'
        exit 0
    }

    if ([Environment]::OSVersion.Version.Build -lt 22621 -or $env:PROCESSOR_ARCHITECTURE -ne 'AMD64') {
        throw 'Se necesita Windows 11 22H2 o posterior de 64 bits (x64).'
    }
    foreach ($file in $files + 'config.ini') {
        if (-not (Test-Path -LiteralPath (Join-Path $PSScriptRoot $file))) { throw "Falta $file. Extrae el ZIP completo antes de instalar." }
    }

    Stop-App
    [void](New-Item -ItemType Directory -Force -Path $dest)
    foreach ($file in $files) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination $dest -Force }
    $config = Join-Path $dest 'config.ini'
    if (-not (Test-Path -LiteralPath $config)) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'config.ini') -Destination $config } # al actualizar se conserva
    Get-ChildItem -LiteralPath $dest -File | Unblock-File

    $exe = Join-Path $dest 'better-taskbar.exe'
    $shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut($link)
    $shortcut.TargetPath = $exe
    $shortcut.WorkingDirectory = $dest
    $shortcut.Save()
    Start-Process -FilePath $exe

    Write-Host 'better-taskbar instalado. Arrancara con Windows.'
    Write-Host "Configuracion: $config"
}
catch {
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}

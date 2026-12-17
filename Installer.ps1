param(
    [string]$GameDir = $env:SH2_EXPLORATION_TARGET,
    [ValidateSet('fr','en')][string]$Language = $(if ((Get-UICulture).TwoLetterISOLanguageName -eq 'fr') { 'fr' } else { 'en' })
)
$ErrorActionPreference = 'Stop'
function Message([string]$French, [string]$English) {
    if ($Language -eq 'fr') { return $French }
    return $English
}
function Install-Exploration {
    if (!$GameDir) {
        Add-Type -AssemblyName System.Windows.Forms
        $picker = New-Object Windows.Forms.FolderBrowserDialog
        try {
            $picker.ShowNewFolderButton = $false
            $picker.Description = Message 'Sélectionne le dossier contenant sh2pc.exe.' 'Select the folder containing sh2pc.exe.'
            if ($picker.ShowDialog() -ne 'OK') { return }
            $GameDir = $picker.SelectedPath
        } finally { $picker.Dispose() }
    }
    $dir = [IO.Path]::GetFullPath($GameDir)
    $exe = Join-Path $dir 'sh2pc.exe'
    $ini = Join-Path $dir 'd3d8.ini'
    $src = Join-Path $PSScriptRoot 'Exploration.asi'
    $dst = Join-Path $dir 'Exploration.asi'
    $backups = @{
        'EFBE3A6EA0969EAF4BD2F36EA8E91BC1D507D4C5655284D1C7FF9861A187F9D0' = '.avant-v2'
        '336118A921D01C20D71425C3333D18D9FFE6A2A25DE2B17430C3B640D40872A0' = '.avant-v2.1'
        '5CCD621760143EF5739D7A480E607283591A8FB1EF8BA9F3ADEAE8D7ED3EFA50' = '.avant-v2.2'
        '6C814CE9F35266F89ED443F939E0E860C03AC03B04B2C21E90E9D18E83468077' = '.avant-v2.2.1'
        'D50C1F495DD400AEE7BD5231DC0E15B68DA1C8329907DF4F44AEB6EA03FFBF0C' = '.avant-v2.2.2'
    }
    function ReadHash([string]$path) {
        $stream = [IO.File]::OpenRead($path)
        $sha = [Security.Cryptography.SHA256]::Create()
        try { [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
        finally { $stream.Dispose(); $sha.Dispose() }
    }
    if (![IO.File]::Exists($exe)) {
        throw (Message 'Choisis le dossier contenant sh2pc.exe.' 'Select the folder containing sh2pc.exe.')
    }
    if (![IO.File]::Exists($ini)) {
        throw (Message 'd3d8.ini est introuvable. Vérifie que Enhanced Edition est installé dans ce dossier.' 'Missing d3d8.ini. Check that Enhanced Edition is installed in this folder.')
    }
    if ((ReadHash $exe) -ne 'F31A221779FADCA4DAE8FE758546ECDE8B88A88FA6E80FAD7DEE115D2EF620E8') {
        throw (Message 'Version de sh2pc.exe incompatible.' 'Unsupported sh2pc.exe version.')
    }
    foreach ($p in [Diagnostics.Process]::GetProcessesByName('sh2pc')) {
        if ($p.MainModule.FileName -eq $exe) { throw (Message 'Ferme le jeu, puis relance la procédure.' 'Close the game, then run the installer again.') }
    }
    $newHash = ReadHash $src
    $previous = if ([IO.File]::Exists($dst)) { ReadHash $dst }
    if ($previous -and !$backups.ContainsKey($previous) -and $previous -ne $newHash) {
        throw (Message 'Une autre version de Exploration.asi se trouve déjà dans ce dossier.' 'This folder already contains a different Exploration.asi.')
    }
    $enc = [Text.Encoding]::GetEncoding(28591)
    $original = [IO.File]::ReadAllText($ini,$enc)
    $asi = [regex]'(?m)^([ \t]*LoadPlugins[ \t]*=[ \t]*)[01]\b'
    if ($asi.Matches($original).Count -ne 1 -or $original -match '(?m)^\s*LoadFromScriptsOnly\s*=\s*1\b') {
        throw (Message 'Configuration ASI personnalisée. Utilise la procédure manuelle du guide du mod.' 'Custom ASI loader configuration. Use the manual installation instructions in the mod guide.')
    }
    $updated = $asi.Replace($original,'${1}1')
    $tmp = Join-Path $dir ([IO.Path]::GetRandomFileName())
    $cfg = $tmp+'.ini'
    $rollback = $tmp+'.bak'
    $iniChanged = $false
    try {
        if ($previous -ne $newHash) { [IO.File]::Copy($src,$tmp) }
        if ($updated -cne $original) {
            if (![IO.File]::Exists($ini+'.avant-Exploration')) { [IO.File]::Copy($ini,$ini+'.avant-Exploration') }
            [IO.File]::WriteAllText($cfg,$updated,$enc)
            [IO.File]::Replace($cfg,$ini,$rollback)
            $iniChanged = $true
        }
        if ($previous -and $previous -ne $newHash) {
            $backup = $dst+$backups[$previous]
            if (![IO.File]::Exists($backup)) { [IO.File]::Copy($dst,$backup) }
            [IO.File]::Replace($tmp,$dst,$tmp+'.old')
        } elseif (!$previous) {
            [IO.File]::Move($tmp,$dst)
        }
    } catch {
        if ($iniChanged) { [IO.File]::Replace($rollback,$ini,$cfg) }
        throw
    } finally {
        foreach ($path in @($tmp,$cfg,$rollback,($tmp+'.old'))) {
            if ([IO.File]::Exists($path)) { [IO.File]::Delete($path) }
        }
    }
    Write-Host (Message 'Exploration v2.2.2 installé. F8 ouvre le menu.' 'Exploration v2.2.2 installed. Press F8 to open the menu.')
}
try {
    Install-Exploration
} catch {
    [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}

param([Parameter(Mandatory=$true)][string]$GameDir)
$ErrorActionPreference = 'Stop'
$dir = [IO.Path]::GetFullPath($GameDir)
$exe = Join-Path $dir 'sh2pc.exe'
$ini = Join-Path $dir 'd3d8.ini'
$src = Join-Path $PSScriptRoot 'Exploration.asi'
$dst = Join-Path $dir 'Exploration.asi'
$backups = @{
    'EFBE3A6EA0969EAF4BD2F36EA8E91BC1D507D4C5655284D1C7FF9861A187F9D0' = '.avant-v2'
    '336118A921D01C20D71425C3333D18D9FFE6A2A25DE2B17430C3B640D40872A0' = '.avant-v2.1'
}
function ReadHash([string]$path) {
    $stream = [IO.File]::OpenRead($path)
    $sha = [Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
    finally { $stream.Dispose(); $sha.Dispose() }
}
if ((ReadHash $exe) -ne 'F31A221779FADCA4DAE8FE758546ECDE8B88A88FA6E80FAD7DEE115D2EF620E8') {
    throw 'Version de sh2pc.exe incompatible.'
}
foreach ($p in [Diagnostics.Process]::GetProcessesByName('sh2pc')) {
    if ($p.MainModule.FileName -eq $exe) { throw 'Ferme le jeu puis relance cet installateur.' }
}
$newHash = ReadHash $src
$previous = if ([IO.File]::Exists($dst)) { ReadHash $dst }
if ($previous -and !$backups.ContainsKey($previous) -and $previous -ne $newHash) {
    throw 'Une autre version de Exploration.asi se trouve deja dans le dossier du jeu.'
}
$enc = [Text.Encoding]::GetEncoding(28591)
$original = [IO.File]::ReadAllText($ini,$enc)
$asi = [regex]'(?m)^([ \t]*LoadPlugins[ \t]*=[ \t]*)[01]\b'
if ($asi.Matches($original).Count -ne 1 -or $original -match '(?m)^\s*LoadFromScriptsOnly\s*=\s*1\b') {
    throw 'Configuration ASI personnalisee. Suis la procedure manuelle du fichier Lisez-moi.txt.'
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
Write-Host 'Exploration v2.1 installed / installe. F8: menu. F6: English / Francais.'

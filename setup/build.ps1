param([string]$Output = (Join-Path $PSScriptRoot 'SH2-Exploration-Setup.exe'))
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$compiler = Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe'
& $compiler /nologo /target:winexe /platform:anycpu /optimize+ /codepage:65001 "/out:$Output" `
    /reference:System.Drawing.dll /reference:System.Windows.Forms.dll `
    "/resource:$root\Exploration.asi,Exploration.asi" "/resource:$root\Installer.ps1,Installer.ps1" `
    "$PSScriptRoot\Setup.cs"
if ($LASTEXITCODE) { throw 'Windows installer compilation failed.' }

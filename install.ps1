param([string]$NotepadRoot='D:\software\Notepad--v3.9.2-win10-portable')
$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot 'dist\SearchShelfNdd.dll'
if(!(Test-Path $source)){throw '请先运行 build.ps1'}
if(!(Test-Path (Join-Path $NotepadRoot 'Notepad--.exe'))){throw '指定目录未找到 Notepad--.exe'}
$destination=Join-Path $NotepadRoot 'plugin\SearchShelfNdd.dll'
if(Test-Path $destination){Copy-Item -LiteralPath $destination -Destination "$destination.bak" -Force}
Copy-Item -LiteralPath $source -Destination $destination -Force
Write-Host "已安装：$destination；重启 Notepad-- 后按 Ctrl+F 使用。"

param([string]$QtRoot="$PSScriptRoot\tools\Qt\5.15.2\msvc2019_64")
$ErrorActionPreference='Stop'
$vswhere='C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe'
$vs=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(!$vs){throw '需要 Visual Studio C++ x64 编译工具。'}
$qmake=Join-Path $QtRoot 'bin\qmake.exe'
if(!(Test-Path $qmake)){throw "找不到 Qt 5.15.2 MSVC x64：$qmake"}
New-Item -ItemType Directory -Force "$PSScriptRoot\build","$PSScriptRoot\build-test" | Out-Null
$dev=Join-Path $vs 'VC\Auxiliary\Build\vcvars64.bat'
Push-Location "$PSScriptRoot\build"
try {cmd /c "`"$dev`" && `"$qmake`" ..\src\SearchShelf.pro && nmake";if($LASTEXITCODE){throw '插件编译失败'}} finally {Pop-Location}
Push-Location "$PSScriptRoot\build-test"
try {cmd /c "`"$dev`" && `"$qmake`" ..\tests\smoke.pro && nmake";if($LASTEXITCODE){throw '测试编译失败'}} finally {Pop-Location}
$env:PATH="$QtRoot\bin;$env:PATH"
$env:QT_QPA_PLATFORM='windows'
& "$PSScriptRoot\dist\smoke.exe"
if($LASTEXITCODE){throw '测试失败'}
Remove-Item Env:QT_QPA_PLATFORM

param(
    [string]$Version = '1.0.0',
    [string]$ReleaseDate = (Get-Date -Format 'yyyy-MM-dd')
)
$ErrorActionPreference = 'Stop'
if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw '版本号格式应为 1.0.0' }
$null = [datetime]::ParseExact($ReleaseDate, 'yyyy-MM-dd', [Globalization.CultureInfo]::InvariantCulture)
$binary = Join-Path $PSScriptRoot 'dist\SearchShelfNdd.dll'
if (!(Test-Path -LiteralPath $binary)) { throw '请先运行 build.ps1 编译并验证插件。' }
$source = Get-Content (Join-Path $PSScriptRoot 'src\SearchShelf.cpp') -Raw -Encoding UTF8
if (!$source.Contains('m_version="' + $Version + '"')) { throw '版本号必须与源码 NDD_PROC_IDENTIFY 中的 m_version 一致。' }
$license = Join-Path $PSScriptRoot 'LICENSE'
if (!(Test-Path -LiteralPath $license)) { $license = Join-Path $PSScriptRoot 'dist\SearchShelfNdd-package\LICENSE' }
if (!(Test-Path -LiteralPath $license)) { throw '缺少 LICENSE，无法打包。' }
$destination = Join-Path $PSScriptRoot "releases\$ReleaseDate-v$Version"
$stage = Join-Path $PSScriptRoot ('build\package-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $destination, (Join-Path $stage 'plugin') | Out-Null
$zipName = "SearchShelfNdd-v$Version-$ReleaseDate-win64.zip"
$note = @"
# SearchShelfNdd v$Version

发布日期：$ReleaseDate。适用于 Windows x64 Notepad-- 3.9.2（Qt 5.15.2 / MSVC）。

## 下载和安装

- [完整安装包](./$zipName)：解压后，将 plugin 目录中的 SearchShelfNdd.dll 复制到 Notepad-- 安装目录的 plugin 文件夹。
- [单独 DLL](./SearchShelfNdd.dll)：用于手动安装或升级。
- [SHA-256 校验值](./SHA256SUMS.txt)。

升级前请完全退出 Notepad--，替换 DLL 后重启，按 Ctrl+F 使用。保留原有 plugin/config 目录即可保留收藏和界面状态。

## 此版本功能

- 关键词收藏、描述、分类、组合筛选、编辑与批量删除。
- 与原 Notepad++ SearchShelf 收藏文件兼容的导入导出。
- 查找／替换页提供位置一致的纯箭头按钮，其他标签页隐藏按钮。
- 展开／收起状态持久化；收起启动时恢复紧凑高度。
- 原生搜索区位置固定，反复切换不会累积高度；支持调整窗口高度。

完整安装包只包含插件、本文和 GPL-3.0 许可证，不包含个人收藏、测试程序或编译缓存。
"@
Set-Content -LiteralPath (Join-Path $destination 'README.md') -Value $note -Encoding UTF8
Copy-Item -LiteralPath $binary -Destination (Join-Path $destination 'SearchShelfNdd.dll') -Force
Copy-Item -LiteralPath $binary -Destination (Join-Path $stage 'plugin\SearchShelfNdd.dll') -Force
Copy-Item -LiteralPath $license -Destination (Join-Path $stage 'LICENSE') -Force
Copy-Item -LiteralPath (Join-Path $destination 'README.md') -Destination (Join-Path $stage 'README.md') -Force
Compress-Archive -Path (Join-Path $stage '*') -DestinationPath (Join-Path $destination $zipName) -Force
$checksums = @($zipName, 'SearchShelfNdd.dll') | ForEach-Object {
    $hash = (Get-FileHash -LiteralPath (Join-Path $destination $_) -Algorithm SHA256).Hash.ToLowerInvariant()
    "$hash  $_"
}
Set-Content -LiteralPath (Join-Path $destination 'SHA256SUMS.txt') -Value $checksums -Encoding ASCII
Write-Host "发布文件已生成：$destination"

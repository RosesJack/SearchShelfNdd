# SearchShelf：Notepad-- 搜索关键词收藏

适配 Windows x64 Notepad-- 3.9.2（Qt 5.15.2 / MSVC）。参考原 Notepad++ SearchShelf 插件实现，复用其 UTF-16 INI 序列化、解析、原子替换及 v1 配置备份逻辑；Qt 界面按 Notepad-- 插件接口重新实现。

## 下载

最新发布：**v1.0.0 · 2026-11-29 · Windows x64**，适用于 Notepad-- 3.9.2。

| 文件 | 下载入口 |
| --- | --- |
| 完整安装包（推荐） | [SearchShelfNdd v1.0.0 · 2026-11-29 · ZIP](https://github.com/RosesJack/SearchShelfNddNotepad--/raw/refs/heads/main/releases/2026-11-29-v1.0.0/SearchShelfNdd-v1.0.0-2026-11-29-win64.zip) |
| 单独插件 DLL | [SearchShelfNdd.dll · v1.0.0 · 2026-11-29](https://github.com/RosesJack/SearchShelfNddNotepad--/raw/refs/heads/main/releases/2026-11-29-v1.0.0/SearchShelfNdd.dll) |
| SHA-256 校验值 | [SHA256SUMS.txt](releases/2026-11-29-v1.0.0/SHA256SUMS.txt) |
| 版本说明及全部文件 | [2026-11-29 · v1.0.0 发布目录](releases/2026-11-29-v1.0.0/) |

发布文件统一保存在 [`releases/`](releases/) 中，按日期和版本号归档。

## 使用

下载上方 ZIP 并解压，将其中 `plugin/SearchShelfNdd.dll` 放入 Notepad-- 安装目录的 `plugin` 文件夹，重新启动程序。按 Ctrl+F，原生搜索窗口底部会显示收藏区。

- 原搜索框输入关键词，填写描述，点击“保存”。同名关键词更新描述并保留分类。
- 单击仅选择，双击将关键词填入原搜索框，不自动执行搜索。搜索选项沿用宿主当前设置。
- 关键词、描述和分类可以组合筛选，关键词与描述采用不区分大小写的字面包含匹配。
- 选中一条，点击“编辑”或按 F2 修改关键词、描述和分类。
- Ctrl / Shift 多选，点击“删除”确认后批量删除。
- 导入支持追加去重和覆盖；追加优先保留已有条目。导出包含全部收藏。
- 查找／替换标签页右侧的纯箭头按钮控制收藏区展开与收起；两页位置一致，与查找页“透明值”同行，其他标签页不显示箭头；收起后整个下方收藏区域完全隐藏。窗口支持拖动上下边框或右下角调整整体高度，保留原生控件的安全最小高度。

## 配置

默认保存到 `Notepad--安装目录\plugin\config\SearchShelf.ini`。创建目录失败时回退到 Qt 的用户应用配置目录。最多 1000 条，关键词最多 4096 个 UTF-16 单元，描述 512，分类 128。与原 Notepad++ 插件的 v1/v2 INI 文件兼容，可以从原插件导出后在此导入。历史 tags 字段保留但不展示。

配置损坏时禁止覆盖。写入失败保留内存原数据。v1 首次保存前自动生成 `.v1.bak` 备份。请通过导入导出迁移数据。

## 构建

安装 Visual Studio C++ x64 编译工具和 Windows SDK，将 Qt 5.15.2 MSVC2019 x64 开发包放入 `tools\Qt\5.15.2\msvc2019_64`。运行 `powershell -ExecutionPolicy Bypass -File .\build.ps1`；也可传入 `-QtRoot` 指定其他路径。脚本编译 DLL 并运行 Qt Windows 窗口回归检查（自动操作测试窗口）。

`src\pluginGl.h` 来自用户提供的 Notepad-- 源码接口。本插件依赖宿主搜索窗口的 `findComboBox` / `findinfilesTab` 对象名，不同版本需重新验证。宿主源码遵循 GPL-3.0，本项目随附其许可证。

## 本次验证

已在所提供的 Notepad-- 3.9.2 便携版中加载 DLL 并检查真实搜索窗口布局。自动回归已通过 DLL 导出接口、中文及控制字符读写、v1 升级备份、失败写入保护、重复挂载保护、保存、组合筛选、双击填入、编辑分类、批量删除与持久化。Qt 5.15.2 的 offscreen/minimal 平台在弹出 QMessageBox 时发生崩溃，测试使用 Windows 平台通过。导入导出复用原插件格式处理，尚未逐个手工验收所有文件对话框与主题/DPI 组合。

展开／收起状态会即时保存在收藏配置同目录的 SearchShelf-ui.ini 中，关闭搜索窗口或重启应用后恢复。收起启动时会同步恢复紧凑高度，避免保留展开时的空白区域。

## 生成发布产物

先运行 `build.ps1` 编译并通过回归检查，再运行：

```powershell
.\package.ps1 -Version 1.0.0 -ReleaseDate 2026-11-29
```

产物生成到 `releases/2026-11-29-v1.0.0/`，包含 ZIP、DLL、校验值和版本说明。后续发版更换日期与版本号，并同步更新本页下载入口；版本号需与源码中插件声明一致。将 README 和对应发布目录一起提交到 GitHub 后，上方链接即可下载。

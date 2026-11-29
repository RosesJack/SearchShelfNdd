# SearchShelfNdd v1.0.0

发布日期：2026-11-29。适用于 Windows x64 Notepad-- 3.9.2（Qt 5.15.2 / MSVC）。

## 下载和安装

- [完整安装包](./SearchShelfNdd-v1.0.0-2026-11-29-win64.zip)：解压后，将 plugin 目录中的 SearchShelfNdd.dll 复制到 Notepad-- 安装目录的 plugin 文件夹。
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

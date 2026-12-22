# TVOD OpenAPI

[TVOD 全能播放器](https://github.com/CyberTvod/TVOD) 的来源插件开发接口。通过一个独立的 DLL，即可为 TVOD 接入新的视频来源，界面、播放、下载管理与播放记录由 TVOD 统一提供。

## 目录

| 路径 | 内容 |
|---|---|
| [include/source_api.h](include/source_api.h) | 插件接口定义，当前接口版本为 16 |
| [doc/插件开发文档.md](doc/插件开发文档.md) | 接口说明、调用流程、版本兼容与故障排查 |
| [example/playlist](example/playlist) | 示例插件：本地片单，包含搜索、分集与播放 |

## 接口特点

- **标准 C ABI**：可使用任意能够生成 x64 原生 DLL 并导出 C 函数的语言开发
- **单一入口**：插件仅需导出 `source_api` 函数，其余接口通过函数表提供
- **按需实现**：搜索、扫码登录、下载、直播与弹幕均为可选功能
- **向后兼容**：自接口版本 15 起，已编译的插件可在后续版本的 TVOD 中直接使用

## 接口版本

| 接口版本 | 新增内容 |
|---|---|
| 15 | 向后兼容的起始版本 |
| 16 | 直播、直播页、直播弹幕、视频弹幕 |

TVOD 加载接口版本不高于自身的插件。TVOD v0.1.0 支持的接口版本为 15，用于该版本的插件须使用[版本 15 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/b824d913704ee020721685e128f70c7cefb4372c/include/source_api.h) 编译。

## 快速开始

1. 安装 Visual Studio 的 C++ 桌面开发组件。
2. 用于 TVOD v0.1.0 时，将 `include\source_api.h` 替换为[版本 15 的头文件](https://github.com/CyberTvod/TVOD_OpenAPI/blob/b824d913704ee020721685e128f70c7cefb4372c/include/source_api.h)。
3. 运行 `example\playlist\build.bat`，生成 `playlist.dll`。
4. 将 `playlist.dll` 复制到 TVOD 程序目录的 `plugins` 文件夹，重新启动 TVOD。

片单文件的格式与使用方法见[插件开发文档](doc/插件开发文档.md)。

## 反馈

接口建议与问题报告请提交至 [Issues](https://github.com/CyberTvod/TVOD_OpenAPI/issues)。

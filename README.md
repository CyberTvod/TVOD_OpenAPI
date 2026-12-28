# TVOD OpenAPI

[TVOD 全能播放器](https://github.com/CyberTvod/TVOD) 的来源插件开发接口。通过一个独立的 DLL，即可为 TVOD 接入新的视频来源，界面、播放、下载管理与播放记录由 TVOD 统一提供。

## 目录

| 路径 | 内容 |
|---|---|
| [include/source_api.h](include/source_api.h) | 插件接口定义，当前接口版本为 20 |
| [doc/插件开发文档.md](doc/插件开发文档.md) | 接口说明、调用流程、版本兼容、故障排查与插件源 |
| [example/playlist](example/playlist) | 示例插件：本地片单，包含搜索、分集与播放 |

## 接口特点

- **标准 C ABI**：可使用任意能够生成 x64 原生 DLL 并导出 C 函数的语言开发
- **单一入口**：插件仅需导出 `source_api` 函数，其余接口通过函数表提供
- **按需实现**：搜索、扫码登录、短信登录、下载、直播、弹幕、体育页、发现页、剧集显示页、剧评与播放栏按钮均为可选功能
- **插件源**：可将插件发布到自己的地址，用户在 TVOD 中添加后即可安装和更新，需要 TVOD v0.2.4.1 及以上版本
- **向后兼容**：自接口版本 15 起，已编译的插件可在后续版本的 TVOD 中直接使用

## 接口版本

| 接口版本 | TVOD 版本 | 新增内容 |
|---|---|---|
| 15 | v0.1.0 及以上 | 向后兼容的起始版本 |
| 16 | v0.1.1 及以上 | 直播、直播页、直播弹幕、视频弹幕 |
| 17 | v0.2.0 及以上 | 发现页、发布者的作品、播放栏按钮、发送视频弹幕 |
| 18 | v0.2.2 及以上 | 剧集显示页 2.0、剧评、短剧滑动切换分集、短信登录、加密媒体播放 |
| 19 | v0.2.3 及以上 | 网页播放、播放栏更换线路、无清晰度的来源 |
| 20 | v0.2.4 及以上 | 体育页、网页播放使用 TVOD 播放栏（切换清晰度与音轨）、同类来源自动编号 |

TVOD 加载接口版本不高于自身的插件。需要支持 TVOD v0.1.0 的插件，应使用[版本 15 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/b824d913704ee020721685e128f70c7cefb4372c/include/source_api.h) 编译；需要支持 v0.1.1 的，应使用[版本 16 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/4fd29fe426acd71f32959efe055104263dc9e2e3/include/source_api.h) 编译；需要支持 v0.2.0 和 v0.2.1 的，应使用[版本 17 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/397bb74a758f6ca9861484a54fc5200236c8a72e/include/source_api.h) 编译；需要支持 v0.2.2 的，应使用[版本 18 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/7173beabfe6c6def916eba6777d902eb4b02ab84/include/source_api.h) 编译；需要支持 v0.2.3 的，应使用[版本 19 的 `source_api.h`](https://github.com/CyberTvod/TVOD_OpenAPI/blob/3033fe558a20f11186631a8788da4557bec1bb30/include/source_api.h) 编译。

## 快速开始

1. 安装 Visual Studio 的 C++ 桌面开发组件。
2. 运行 `example\playlist\build.bat`，生成 `playlist.dll`。
3. 将 `playlist.dll` 复制到 TVOD（v0.2.4 或更高版本）程序目录的 `plugins` 文件夹，重新启动 TVOD。

片单文件的格式与使用方法见[插件开发文档](doc/插件开发文档.md)。

## 反馈

接口建议与问题报告请提交至 [Issues](https://github.com/CyberTvod/TVOD_OpenAPI/issues)。

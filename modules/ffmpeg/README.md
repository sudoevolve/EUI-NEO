# FFmpeg 视频示例

本目录集中保存动态纹理与 FFmpeg 视频帧的集成示例、说明和构建规则。
可执行目标仍为 `ffmpeg_video_player`，源码位于
[`examples/ffmpeg_video_player.cpp`](examples/ffmpeg_video_player.cpp)。

[`examples/dynamic_texture.cpp`](examples/dynamic_texture.cpp) 使用人工生成的帧展示
ImageStream，作为视频帧提交的对照示例。它由 `EUI_BUILD_APPS=ON` 启用，
只依赖 `eui::neo`，不需要 FFmpeg 开发文件。

本目录只提供应用层示例，不提供 `eui::module_ffmpeg` 公共库。
默认不查找或链接 FFmpeg。启用 `EUI_ENABLE_MODULES=ON` 和
`EUI_BUILD_FFMPEG_VIDEO_EXAMPLE=ON` 后才注册视频播放器；该显式开关独立于
`EUI_BUILD_APPS`，因此可以只构建视频示例。

依赖安装、构建命令、运行方式和测试媒体见
[FFmpeg 视频播放示例](examples/ffmpeg_video_player.md)。

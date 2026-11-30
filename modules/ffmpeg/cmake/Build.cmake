if(EUI_BUILD_APPS)
    add_executable(dynamic_texture "${CMAKE_CURRENT_LIST_DIR}/../examples/dynamic_texture.cpp")
    eui_neo_configure_bundled_app(dynamic_texture)
endif()

if(NOT EUI_BUILD_FFMPEG_VIDEO_EXAMPLE)
    return()
endif()

# 只有显式启用视频播放器时查找 FFmpeg，动态纹理示例不链接解码器。
find_package(FFMPEG REQUIRED)
if(NOT FFMPEG_FOUND OR NOT FFMPEG_INCLUDE_DIRS OR NOT FFMPEG_LIBRARIES)
    message(FATAL_ERROR
        "FFmpeg development files are required. Install ffmpeg with vcpkg and configure with its toolchain file.")
endif()

add_executable(ffmpeg_video_player "${CMAKE_CURRENT_LIST_DIR}/../examples/ffmpeg_video_player.cpp")
eui_neo_configure_bundled_app(ffmpeg_video_player)
target_include_directories(ffmpeg_video_player PRIVATE ${FFMPEG_INCLUDE_DIRS})
target_link_directories(ffmpeg_video_player PRIVATE ${FFMPEG_LIBRARY_DIRS})
target_link_libraries(ffmpeg_video_player PRIVATE ${FFMPEG_LIBRARIES})

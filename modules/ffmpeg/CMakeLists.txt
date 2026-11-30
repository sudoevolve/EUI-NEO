option(EUI_BUILD_FFMPEG_VIDEO_EXAMPLE "Build the optional FFmpeg video playback example." OFF)

set_property(GLOBAL APPEND PROPERTY EUI_NEO_MODULE_BUILD_SCRIPTS
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Build.cmake")

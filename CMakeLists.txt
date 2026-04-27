cmake_minimum_required(VERSION 3.16)

project(HelloQtCMake LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets OpenGLWidgets)

set(FFMPEG_PATH "D:/ffmpeg/ffmpeg-6.0-full_build-shared")
include_directories(${FFMPEG_PATH}/include)
link_directories(${FFMPEG_PATH}/lib)

add_executable(player
    main.cpp
    mainwindow.cpp
    videowidget.cpp
    videodecoder.cpp
    playercontroller.cpp
)

target_link_libraries(player PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::OpenGLWidgets
    avformat avcodec swscale swresample avutil
)

target_include_directories(player PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

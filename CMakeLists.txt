cmake_minimum_required(VERSION 3.16)
project(InkbladeCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(Inkblade WIN32
    src/main.cpp
    src/data.cpp
    src/audio.cpp
    src/renderer.cpp
    src/game.cpp
)

target_include_directories(Inkblade PRIVATE src)
target_compile_definitions(Inkblade PRIVATE UNICODE _UNICODE)

if(MSVC)
    target_compile_options(Inkblade PRIVATE /W4 /O2 /EHsc)
else()
    target_compile_options(Inkblade PRIVATE -Wall -Wextra -O2)
    target_link_options(Inkblade PRIVATE -mwindows)
endif()

target_link_libraries(Inkblade PRIVATE gdiplus winmm user32 gdi32)

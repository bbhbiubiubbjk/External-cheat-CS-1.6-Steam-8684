cmake_minimum_required(VERSION 3.20)
project(cs16_external CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SRC_FILES "src/*.cpp")

add_executable(cs16_external ${SRC_FILES})

target_include_directories(cs16_external PRIVATE
    src
    imgui-master
    imgui-master/backends
)

target_sources(cs16_external PRIVATE
    imgui-master/imgui.cpp
    imgui-master/imgui_draw.cpp
    imgui-master/imgui_tables.cpp
    imgui-master/imgui_widgets.cpp
    imgui-master/backends/imgui_impl_dx9.cpp
    imgui-master/backends/imgui_impl_win32.cpp
)

target_link_libraries(cs16_external PRIVATE d3d9 dwmapi)

@echo off
setlocal

echo =========================================
echo Building CS 1.6 External with g++
echo =========================================

if not exist build mkdir build

set CXX=g++
rem Suppress known compiler warnings.
set CXXFLAGS=-std=c++17 -O2 -Wall -Wno-unused-variable -Wno-unused-but-set-variable -Wno-array-bounds -Wno-unknown-pragmas
set INCLUDES=-I src -I imgui-master -I imgui-master/backends
set LIBS=-ld3d9 -ldwmapi -lole32 -lgdi32 -luser32 -limm32

set SRC_FILES=^
 src/main.cpp ^
 src/common/math_utils.cpp ^
 src/core/memory.cpp ^
 src/core/process.cpp ^
 src/core/game_context.cpp ^
 src/game/entity.cpp ^
 src/game/local_player.cpp ^
 src/features/esp.cpp ^
 src/features/aimbot.cpp ^
 src/features/autospace.cpp ^
 src/overlay/dx9_renderer.cpp ^
 src/overlay/overlay_window.cpp ^
 src/ui/menu.cpp ^
 imgui-master/imgui.cpp ^
 imgui-master/imgui_draw.cpp ^
 imgui-master/imgui_tables.cpp ^
 imgui-master/imgui_widgets.cpp ^
 imgui-master/backends/imgui_impl_win32.cpp ^
 imgui-master/backends/imgui_impl_dx9.cpp

echo Compiling...
%CXX% %CXXFLAGS% %INCLUDES% %SRC_FILES% -o build/cs16_external.exe %LIBS%

if %errorlevel% neq 0 (
    echo.
    echo =========================================
    echo BUILD FAILED! Check errors above.
    echo =========================================
    pause
    exit /b %errorlevel%
)

echo.
echo =========================================
echo BUILD SUCCESSFUL!
echo Executable: build\cs16_external.exe
echo =========================================
pause

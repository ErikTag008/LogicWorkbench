# CMake reads this file and generates the Visual Studio project from it.
cmake_minimum_required(VERSION 3.24)
# SDL is written in C, so we need C as well as C++.
project(LogicWorkbench LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Download the libraries the first time CMake runs (this needs internet).
# SDL opens the window and reads the mouse and keyboard. Dear ImGui draws the UI.
# nlohmann/json reads and writes the save file.
include(FetchContent)

# Build SDL into our .exe, so there is no SDL3.dll to copy around.
set(SDL_SHARED OFF)
set(SDL_STATIC ON)
set(SDL_TEST_LIBRARY OFF)

FetchContent_Declare(SDL3
    URL https://github.com/libsdl-org/SDL/archive/refs/tags/release-3.4.22.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
)
FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.93.1.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
)
FetchContent_MakeAvailable(SDL3 imgui json)

# ImGui has no CMakeLists.txt of its own, so we list its files here.
# The two "backends" connect ImGui to SDL: one for input, one for drawing.
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC SDL3::SDL3)

# Turn on extra compiler warnings. This comes after the libraries,
# so it only affects our own code.
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Lets us write #include "core/Component.h" from any file.
include_directories(src)

# Every .cpp file in src/core goes in this list (headers don't need to).
set(CORE_FILES
    src/core/Component.cpp
    src/core/Gates.cpp
    src/core/Switch.cpp
    src/core/LED.cpp
    src/core/Circuit.cpp
    src/core/TruthTable.cpp
    src/core/Command.cpp
    src/core/CircuitCommands.cpp
    src/core/ComponentType.cpp
    src/core/Challenge.cpp
    src/core/VerilogExport.cpp
)

# Program 1: the app.
add_executable(logic_workbench 
    src/app/main.cpp 
    src/app/Editor.cpp
    src/app/MoveCommand.cpp
    src/app/Game.cpp
    src/app/Drawing.cpp
    src/app/Theme.cpp
    src/app/SaveData.cpp
    src/app/FileDialog.cpp
    ${CORE_FILES})
target_link_libraries(logic_workbench imgui nlohmann_json::nlohmann_json)

# Program 2: the tests. It uses the same core files, but has its own main().
# It does not link SDL or ImGui, so src/core can't depend on them by accident.
add_executable(logic_tests tests/tests.cpp src/app/SaveData.cpp ${CORE_FILES})
target_link_libraries(logic_tests nlohmann_json::nlohmann_json)

# Lets Visual Studio and GitHub run the tests.
enable_testing()
add_test(NAME logic_tests COMMAND logic_tests)

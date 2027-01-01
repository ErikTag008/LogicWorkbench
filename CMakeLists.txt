cmake_minimum_required(VERSION 3.24)
# SDL is written in C, so we need C as well as C++.
project(LogicWorkbench LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build the C++ runtime into our .exe, so it runs on PCs without the Visual C++ runtime installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The first configure needs internet.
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

# ImGui's own tool turns the font into a C array, so the font ends up inside our .exe.
add_executable(embed_font ${imgui_SOURCE_DIR}/misc/fonts/binary_to_compressed_c.cpp)
set(FONT_FILE ${CMAKE_SOURCE_DIR}/assets/Aileron-SemiBold.otf)
set(FONT_HEADER ${CMAKE_BINARY_DIR}/AileronFont.h)
add_custom_command(OUTPUT ${FONT_HEADER}
    COMMAND embed_font ${FONT_FILE} Aileron > ${FONT_HEADER}
    DEPENDS embed_font ${FONT_FILE})

# After the libraries, so the warnings only apply to our own code.
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

include_directories(src)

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

add_executable(logic_workbench 
    src/app/main.cpp 
    src/app/Editor.cpp
    src/app/MoveCommand.cpp
    src/app/Game.cpp
    src/app/Drawing.cpp
    src/app/Theme.cpp
    src/app/SaveData.cpp
    src/app/FileDialog.cpp
    ${FONT_HEADER}
    ${CORE_FILES})
target_link_libraries(logic_workbench imgui nlohmann_json::nlohmann_json)
target_include_directories(logic_workbench PRIVATE ${CMAKE_BINARY_DIR})

# Debug keeps the console window, because errors are printed there.
set_target_properties(logic_workbench PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)

# The tests don't link SDL or ImGui, so src/core can't depend on them by accident.
add_executable(logic_tests tests/tests.cpp src/app/SaveData.cpp ${CORE_FILES})
target_link_libraries(logic_tests nlohmann_json::nlohmann_json)

enable_testing()
add_test(NAME logic_tests COMMAND logic_tests)

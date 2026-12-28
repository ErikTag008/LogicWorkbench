# CMake reads this file and generates the Visual Studio project from it.
cmake_minimum_required(VERSION 3.24)
project(LogicWorkbench LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Turn on extra compiler warnings.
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
)

# Program 1: the app.
add_executable(logic_workbench src/app/main.cpp ${CORE_FILES})

# Program 2: the tests. It uses the same core files, but has its own main().
add_executable(logic_tests tests/tests.cpp ${CORE_FILES})

# Lets Visual Studio and GitHub run the tests.
enable_testing()
add_test(NAME logic_tests COMMAND logic_tests)

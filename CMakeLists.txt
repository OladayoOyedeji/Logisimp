# File: root/CMakeLists.txt

cmake_minimum_required(VERSION 3.16)
project(Logisimp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Keep outputs (Logisimp.html/js/wasm) directly in build/ so the workflow paths don't change
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

find_package(Qt6 REQUIRED COMPONENTS Widgets OpenGLWidgets)

add_subdirectory(backend)
add_subdirectory(UI)

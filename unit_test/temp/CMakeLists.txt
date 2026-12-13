cmake_minimum_required(VERSION 3.16)
project(LogicTest VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build the engine (skip if a parent project already defined it)
if(NOT TARGET logic_engine)
    add_subdirectory(../backend backend_build)
endif()

# GoogleTest
include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(logic_tests Test.cpp)
target_link_libraries(logic_tests PRIVATE logic_engine GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(logic_tests)

# Convenience: `cmake --build build --target r` builds, then runs the tests
add_custom_target(r
    COMMAND logic_tests
    DEPENDS logic_tests
    USES_TERMINAL
)

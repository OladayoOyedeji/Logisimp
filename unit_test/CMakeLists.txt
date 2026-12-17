cmake_minimum_required(VERSION 3.16)
project(LogicTest VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET logic_engine)
    add_subdirectory(../backend backend_build)
endif()

include(FetchContent)
FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(logic_tests
  src/TestDec.cpp
  src/TestMux.cpp
  src/TestDec.cpp
  src/TestComparator.cpp
  src/TestEnc.cpp
  src/TestDFlipFlop.cpp
  src/TestSRLatch.cpp
  src/TestFullAdder.cpp
  src/TestTruthTable.cpp
)

target_include_directories(logic_tests PRIVATE include)
target_link_libraries(logic_tests PRIVATE logic_engine GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(logic_tests)

add_custom_target(r
    COMMAND logic_tests
    DEPENDS logic_tests
    USES_TERMINAL
)

# File: backend/CMakeLists.h

file(GLOB LOGIC_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LOGIC_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Test.cpp
)

add_library(logic_engine STATIC ${LOGIC_SOURCES})
target_include_directories(logic_engine PUBLIC include)

# The truth table generator simulates rows on several threads. The web
# build links against single-threaded Qt, so it runs them on one thread
# (see TruthTable.cpp) and must not pull in pthreads.
if(NOT EMSCRIPTEN)
    find_package(Threads REQUIRED)
    target_link_libraries(logic_engine PUBLIC Threads::Threads)
endif()

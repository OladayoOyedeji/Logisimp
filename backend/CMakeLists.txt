# File: backend/CMakeLists.h

file(GLOB LOGIC_SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM LOGIC_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Test.cpp
)

add_library(logic_engine STATIC ${LOGIC_SOURCES})
target_include_directories(logic_engine PUBLIC include)

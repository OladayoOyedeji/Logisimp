# File: UI/CMakeLists.txt

qt_add_executable(Logisimp
    MANUAL_FINALIZATION
    main.cpp
    mainwindow.cpp mainwindow.h mainwindow.ui
    canvas.cpp canvas.h
    circuit.cpp circuit.h
    gate.cpp gate.h
    gates.h
    port.cpp port.h
    wire.cpp wire.h
    spritesheet.cpp spritesheet.h
    circuitcontroller.cpp circuitcontroller.h
    camera.cpp camera.h
    projectserializer.cpp projectserializer.h
    customgate.cpp customgate.h
    truthtabledialog.cpp truthtabledialog.h
    # app_resources.qrc   <- add your .qrc file here (path relative to UI/)
)

if(EMSCRIPTEN)
    # Web: package resources/ into Logisimp.data, mounted at /resources
    target_link_options(Logisimp PRIVATE
      "SHELL:--preload-file ${CMAKE_SOURCE_DIR}/resources@/resources")
    target_link_options(Logisimp PRIVATE -sASYNCIFY)
else()
    # Desktop: embed as before
    file(GLOB_RECURSE RES_FILES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/resources/*")
    foreach(f ${RES_FILES})
        file(RELATIVE_PATH rel "${CMAKE_SOURCE_DIR}" "${f}")
        set_source_files_properties("${f}" PROPERTIES QT_RESOURCE_ALIAS "${rel}")
    endforeach()
    qt_add_resources(Logisimp "app_resources" PREFIX "/" FILES ${RES_FILES})
    
endif()

# file(GLOB_RECURSE RES_FILES CONFIGURE_DEPENDS
#     "${CMAKE_SOURCE_DIR}/resources/*"
# )

# if(NOT RES_FILES)
#     message(FATAL_ERROR "No resource files found in ${CMAKE_SOURCE_DIR}/resources")
# endif()
# message(STATUS "Embedding resources: ${RES_FILES}")

# # Give each file an alias so it loads as :/resources/<relative path>
# set(RES_ALIASED "")
# foreach(f ${RES_FILES})
#     file(RELATIVE_PATH rel "${CMAKE_SOURCE_DIR}" "${f}")
#     set_source_files_properties("${f}" PROPERTIES QT_RESOURCE_ALIAS "${rel}")
#     list(APPEND RES_ALIASED "${f}")
# endforeach()

# qt_add_resources(Logisimp "app_resources"
#     PREFIX "/"
#     FILES ${RES_ALIASED}
# )


# target_link_libraries(Logisimp PRIVATE
#     Qt6::Widgets
#     Qt6::OpenGLWidgets
#     logic_engine
# )

target_link_libraries(Logisimp PRIVATE
    Qt6::Widgets
    logic_engine
)

if(NOT EMSCRIPTEN)
    target_link_libraries(Logisimp PRIVATE Qt6::OpenGLWidgets)
endif()

set_target_properties(Logisimp PROPERTIES
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

# if(EMSCRIPTEN)
#     target_compile_options(Logisimp PRIVATE -Os)
#     target_link_options(Logisimp PRIVATE -Os)
# endif()

qt_finalize_executable(Logisimp)

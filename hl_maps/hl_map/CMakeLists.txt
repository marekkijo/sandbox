# The part of the viewer that does not draw: reading .map files and turning
# brushes into polygons.
set(SRC_FILES
    brush.cpp
    brush.hpp
    entities.cpp
    entities.hpp
    map_file.cpp
    map_file.hpp)

add_library(hl_map STATIC ${SRC_FILES})

target_include_directories(
  hl_map PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(hl_map PUBLIC glm::glm)

configure_sandbox_target(hl_map FILES ${SRC_FILES})

if(NOT EMSCRIPTEN)
  add_subdirectory(${TESTS_DIRECTORY})
endif()

# The part of the demo that does not draw: the field of the balls and marching
# cubes.
set(SRC_FILES field.cpp field.hpp marching_cubes.cpp marching_cubes.hpp)

add_library(metaballs_common STATIC ${SRC_FILES})

target_include_directories(
  metaballs_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(metaballs_common PUBLIC glm::glm)

configure_sandbox_target(metaballs_common FILES ${SRC_FILES})

if(NOT EMSCRIPTEN)
  add_subdirectory(${TESTS_DIRECTORY})
endif()

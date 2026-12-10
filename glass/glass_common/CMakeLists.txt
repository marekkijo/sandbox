# The part of the demo that does not draw: meshes for the GPU (STL files,
# smooth normals, a bounding volume hierarchy) and the optics of glass.
set(SRC_FILES
    mesh.cpp
    mesh.hpp
    optics.cpp
    optics.hpp
    stl.cpp
    stl.hpp)

add_library(glass_common STATIC ${SRC_FILES})

target_include_directories(
  glass_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(glass_common PUBLIC glm::glm)

configure_sandbox_target(glass_common FILES ${SRC_FILES})

if(NOT EMSCRIPTEN)
  add_subdirectory(${TESTS_DIRECTORY})
endif()

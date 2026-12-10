cmake_minimum_required(VERSION 3.30)

project(sandbox CXX)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(cmake/ResourceUtils.cmake)
include(cmake/TargetUtils.cmake)
include(cmake/TestsUtils.cmake)
enable_testing()

if(EMSCRIPTEN)
  set(CMAKE_EXECUTABLE_SUFFIX ".html")
  # Exception and pthread flags must match the vcpkg triplet of the preset, so
  # they apply to every target.
  add_compile_options(${PRESET_COMPILE_OPTIONS})
  add_link_options(${PRESET_LINK_OPTIONS})
endif()

find_package(assimp CONFIG REQUIRED)
find_package(
  Boost
  COMPONENTS program_options
  REQUIRED)
find_path(CGLTF_INCLUDE_DIRS "cgltf.h")
find_package(glm CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)

if(NOT EMSCRIPTEN)
  find_package(
    FFMPEG
    COMPONENTS avcodec avformat avutil swscale
    REQUIRED)
  find_package(glad CONFIG REQUIRED)
  find_package(libdatachannel CONFIG REQUIRED)
  find_package(GTest CONFIG REQUIRED)
endif()

set(SOURCE_GROUP_LABEL src)

if(NOT EMSCRIPTEN)
  add_subdirectory(streaming)
endif()

add_subdirectory(ai)
add_subdirectory(gp)
add_subdirectory(demo_kit)
add_subdirectory(loaders)
add_subdirectory(msc)
add_subdirectory(metaballs)
add_subdirectory(glass)
add_subdirectory(wolf)
add_subdirectory(real_chess)
add_subdirectory(retro2006)
add_subdirectory(hl_maps)
add_subdirectory(tweener)
add_subdirectory(tictactoe3d)
add_subdirectory(glow)
add_subdirectory(tsp)
add_subdirectory(clouds)

# Copy compile_commands.json to the source directory if using Ninja or
# Makefiles. compile_commands.json is used by clang-tidy and other tools to
# replicate the build commands.)
if(CMAKE_GENERATOR MATCHES "Ninja" OR CMAKE_GENERATOR MATCHES "Makefiles")
  set(COMPILE_COMMANDS_SRC "${CMAKE_BINARY_DIR}/compile_commands.json")
  set(COMPILE_COMMANDS_DST "${CMAKE_SOURCE_DIR}/compile_commands.json")

  add_custom_target(
    copy_compile_commands ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${COMPILE_COMMANDS_SRC}"
            "${COMPILE_COMMANDS_DST}"
    DEPENDS "${COMPILE_COMMANDS_SRC}"
    COMMENT "Copying compile_commands.json to source directory")
endif()

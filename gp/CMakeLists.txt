# CMakeLists.txt for GP Library
#
# This CMake file creates the General Purpose (GP) libraries:
#
# * gp - the SDL scene base classes and window, the OpenGL wrappers, input
#   events, math and helper functions. Every program links it.
# * gp_json - converts input events to and from JSON.
# * gp_ffmpeg - RAII wrappers of FFmpeg (desktop builds only).
#
# The last two are separate so that only the programs that use FFmpeg or JSON
# link them.

set(SOLUTION_FOLDER gp)

file(
  GLOB_RECURSE
  GP_FILES
  CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/gl/*"
  "${CMAKE_CURRENT_SOURCE_DIR}/math/*"
  "${CMAKE_CURRENT_SOURCE_DIR}/misc/*"
  "${CMAKE_CURRENT_SOURCE_DIR}/sdl/*"
  "${CMAKE_CURRENT_SOURCE_DIR}/utils/*")

add_library(gp STATIC ${GP_FILES})

target_include_directories(
  gp PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)
target_include_directories(gp PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(gp PUBLIC glm::glm)
target_link_libraries(gp PUBLIC SDL3::SDL3)
if(TARGET SDL3_ttf::SDL3_ttf)
  set(SDL3_TTF_TARGET SDL3_ttf::SDL3_ttf)
elseif(TARGET SDL3_ttf::SDL3_ttf-shared)
  set(SDL3_TTF_TARGET SDL3_ttf::SDL3_ttf-shared)
elseif(TARGET SDL3_ttf::SDL3_ttf-static)
  set(SDL3_TTF_TARGET SDL3_ttf::SDL3_ttf-static)
else()
  message(
    FATAL_ERROR
      "SDL3_ttf was found, but no supported imported target is available. Expected one of: SDL3_ttf::SDL3_ttf, SDL3_ttf::SDL3_ttf-shared, or SDL3_ttf::SDL3_ttf-static."
  )
endif()
target_link_libraries(gp PUBLIC ${SDL3_TTF_TARGET})

if(NOT EMSCRIPTEN)
  target_link_libraries(gp PUBLIC glad::glad)
endif()

configure_sandbox_target(gp FILES ${GP_FILES} SOURCE_TREE
                         ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB_RECURSE GP_JSON_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/json/*")

add_library(gp_json STATIC ${GP_JSON_FILES})
target_link_libraries(gp_json PUBLIC gp nlohmann_json::nlohmann_json)
configure_sandbox_target(gp_json FILES ${GP_JSON_FILES} SOURCE_TREE
                         ${CMAKE_CURRENT_SOURCE_DIR})

if(NOT EMSCRIPTEN)
  file(GLOB_RECURSE GP_FFMPEG_FILES CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/ffmpeg/*")

  add_library(gp_ffmpeg STATIC ${GP_FFMPEG_FILES})
  target_include_directories(
    gp_ffmpeg PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
                     ${FFMPEG_INCLUDE_DIRS})
  target_link_directories(gp_ffmpeg PUBLIC ${FFMPEG_LIBRARY_DIRS})
  target_link_libraries(gp_ffmpeg PUBLIC ${FFMPEG_LIBRARIES})
  configure_sandbox_target(gp_ffmpeg FILES ${GP_FFMPEG_FILES} SOURCE_TREE
                           ${CMAKE_CURRENT_SOURCE_DIR})

  add_subdirectory(${TESTS_DIRECTORY})
endif()

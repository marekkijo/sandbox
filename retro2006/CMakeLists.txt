set(SOLUTION_FOLDER retro2006)

# One executable per program: the original sources from 2006 plus retro_common
# (glenv, OpenGL 1.1 emulation).
function(add_retro_program target_name)
  file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.h)

  add_executable(${target_name} ${SRC_FILES})
  target_link_libraries(${target_name} retro_common)
  if(EMSCRIPTEN)
    target_link_options(${target_name} PRIVATE "-sALLOW_MEMORY_GROWTH=1")
  endif()
  # The 2006 code: keep the warnings of today's compilers about it quiet.
  if(NOT MSVC)
    target_compile_options(${target_name} PRIVATE -w)
  endif()

  # The programs open their files by paths relative to the working directory:
  # data/ goes next to the executable, with the fonts of the glenv panel.
  set(resources ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/retro_common/fonts)
  set(destinations fonts)
  if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/data)
    list(APPEND resources data)
    list(APPEND destinations .)
  endif()
  add_target_resources(${target_name} RESOURCES ${resources} DESTINATIONS
                       ${destinations})

  configure_sandbox_target(${target_name} FILES ${SRC_FILES})
endfunction()

add_subdirectory(retro_common)
add_subdirectory(retro_001_shapes)
add_subdirectory(retro_002_snow)
add_subdirectory(retro_003_solar_system)
add_subdirectory(retro_004_light_shadow)
add_subdirectory(retro_005_snow_koch)
add_subdirectory(retro_005_anaglyph)
add_subdirectory(retro_006_stl_viewer)
add_subdirectory(retro_008_motion_blur)

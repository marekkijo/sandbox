set(SOLUTION_FOLDER retro2006)

# Adds a program from the sources in the current directory.
function(add_retro_program target_name)
  file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

  add_executable(${target_name} ${SRC_FILES})
  target_link_libraries(${target_name} retro_common)
  if(EMSCRIPTEN)
    target_link_options(${target_name} PRIVATE "-sALLOW_MEMORY_GROWTH=1")
  endif()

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

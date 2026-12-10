file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(hl_maps ${SRC_FILES})
target_link_libraries(hl_maps demo_kit hl_map)
if(EMSCRIPTEN)
  target_link_options(hl_maps PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()
add_target_resources(hl_maps RESOURCES data DESTINATIONS data)

configure_sandbox_target(hl_maps FILES ${SRC_FILES})

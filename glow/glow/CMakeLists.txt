file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(glow ${SRC_FILES})
target_link_libraries(glow demo_kit tweener)
if(EMSCRIPTEN)
  target_link_options(glow PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

configure_sandbox_target(glow FILES ${SRC_FILES})

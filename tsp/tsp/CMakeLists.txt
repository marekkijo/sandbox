file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(tsp ${SRC_FILES})
target_link_libraries(tsp demo_kit)
if(EMSCRIPTEN)
  target_link_options(tsp PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

configure_sandbox_target(tsp FILES ${SRC_FILES})

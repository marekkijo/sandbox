file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(clouds ${SRC_FILES})
target_link_libraries(clouds demo_kit)
if(EMSCRIPTEN)
  target_link_options(clouds PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

configure_sandbox_target(clouds FILES ${SRC_FILES})

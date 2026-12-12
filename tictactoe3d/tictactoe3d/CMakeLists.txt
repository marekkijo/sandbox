file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(tictactoe3d ${SRC_FILES})
target_link_libraries(tictactoe3d demo_kit tweener)
if(EMSCRIPTEN)
  target_link_options(tictactoe3d PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

# The font of the texts, shared with ai_pong.
add_target_resources(tictactoe3d RESOURCES ${CMAKE_SOURCE_DIR}/ai/ai_pong/data
                     DESTINATIONS data)

configure_sandbox_target(tictactoe3d FILES ${SRC_FILES})

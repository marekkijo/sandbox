file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(tweener_demo ${SRC_FILES})
target_link_libraries(tweener_demo gp demo_kit tweener)

# The font of the labels, shared with ai_pong.
add_target_resources(tweener_demo RESOURCES ${CMAKE_SOURCE_DIR}/ai/ai_pong/data
                     DESTINATIONS data)

configure_sandbox_target(tweener_demo FILES ${SRC_FILES})

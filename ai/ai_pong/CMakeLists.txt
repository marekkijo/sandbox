file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(ai_pong ${SRC_FILES})

target_link_libraries(ai_pong ai_common)
target_link_libraries(ai_pong Boost::program_options)

add_target_resources(ai_pong RESOURCES data)

configure_sandbox_target(ai_pong FILES ${SRC_FILES})

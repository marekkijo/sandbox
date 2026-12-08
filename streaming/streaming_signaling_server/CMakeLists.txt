file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(streaming_signaling_server ${SRC_FILES})

target_link_libraries(streaming_signaling_server streaming_common)
target_link_libraries(streaming_signaling_server Boost::program_options)
target_link_libraries(streaming_signaling_server LibDataChannel::LibDataChannel)

configure_sandbox_target(streaming_signaling_server FILES ${SRC_FILES})

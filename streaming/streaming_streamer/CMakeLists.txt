file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(streaming_streamer ${SRC_FILES})

target_link_libraries(streaming_streamer streaming_common)
target_link_libraries(streaming_streamer Boost::program_options)
target_link_libraries(streaming_streamer LibDataChannel::LibDataChannel)

add_target_resources(streaming_streamer RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(streaming_streamer FILES ${SRC_FILES})

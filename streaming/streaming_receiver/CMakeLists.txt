file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(streaming_receiver ${SRC_FILES})

target_link_libraries(streaming_receiver streaming_common)
target_link_libraries(streaming_receiver Boost::program_options)
target_link_libraries(streaming_receiver LibDataChannel::LibDataChannel)

add_target_resources(streaming_receiver RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(streaming_receiver FILES ${SRC_FILES})

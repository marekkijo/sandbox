file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(streaming_encode_decode ${SRC_FILES})

target_link_libraries(streaming_encode_decode streaming_common)
target_link_libraries(streaming_encode_decode Boost::program_options)

add_target_resources(streaming_encode_decode RESOURCES shaders
                     COPY_IF_DIFFERENT)

configure_sandbox_target(streaming_encode_decode FILES ${SRC_FILES})

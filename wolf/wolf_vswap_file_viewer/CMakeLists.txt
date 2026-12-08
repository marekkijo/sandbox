file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(wolf_vswap_file_viewer ${SRC_FILES})

target_link_libraries(wolf_vswap_file_viewer wolf_common)
target_link_libraries(wolf_vswap_file_viewer Boost::program_options)

if(EMSCRIPTEN)
  target_link_options(wolf_vswap_file_viewer PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

add_target_resources(wolf_vswap_file_viewer RESOURCES ${DATA_DIR} DESTINATIONS
                     data)
add_target_resources(wolf_vswap_file_viewer RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(wolf_vswap_file_viewer FILES ${SRC_FILES})

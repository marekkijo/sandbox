file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(wolf_geometry_test ${SRC_FILES})

target_link_libraries(wolf_geometry_test wolf_common)
target_link_libraries(wolf_geometry_test Boost::program_options)

add_target_resources(wolf_geometry_test RESOURCES ${DATA_DIR} DESTINATIONS data)

configure_sandbox_target(wolf_geometry_test FILES ${SRC_FILES})

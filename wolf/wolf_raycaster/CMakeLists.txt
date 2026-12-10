file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(wolf_raycaster ${SRC_FILES})

target_link_libraries(wolf_raycaster wolf_common demo_kit)
target_link_libraries(wolf_raycaster Boost::program_options)

add_target_resources(wolf_raycaster RESOURCES ${DATA_DIR} DESTINATIONS data)

configure_sandbox_target(wolf_raycaster FILES ${SRC_FILES})

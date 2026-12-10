file(GLOB TESTS_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_test_target(hl_map_tests FILES ${TESTS_FILES} DEPS hl_map)

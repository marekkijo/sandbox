file(GLOB TESTS_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_test_target(metaballs_common_tests FILES ${TESTS_FILES} DEPS
                metaballs_common)

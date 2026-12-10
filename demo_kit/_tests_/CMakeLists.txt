file(GLOB TESTS_FILES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
add_test_target(demo_kit_tests FILES ${TESTS_FILES} DEPS demo_kit
                nlohmann_json::nlohmann_json)

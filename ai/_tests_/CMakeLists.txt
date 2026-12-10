file(GLOB_RECURSE LEARNING_TESTS_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/learning_tests/*")
add_test_target(ai_learning_tests FILES ${LEARNING_TESTS_FILES} DEPS
                ai_pong_core)

file(GLOB_RECURSE UTILS_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/utils/*")

add_library(utils STATIC ${UTILS_FILES})
target_link_libraries(utils PRIVATE GTest::gtest GTest::gtest_main GTest::gmock
                                    GTest::gmock_main)
target_include_directories(utils PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
configure_sandbox_target(utils FILES ${UTILS_FILES} FOLDER
                         ${SOLUTION_FOLDER}/${TESTS_DIRECTORY})

file(GLOB_RECURSE SDL_TESTS_FILES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/sdl_tests/*")
add_test_target(sdl_tests FILES ${SDL_TESTS_FILES} DEPS utils gp)

file(GLOB_RECURSE EVENT_TESTS_FILES "${CMAKE_CURRENT_SOURCE_DIR}/event_tests/*")
add_test_target(event_tests FILES ${EVENT_TESTS_FILES} DEPS gp gp_json)

file(GLOB_RECURSE GL_TESTS_FILES "${CMAKE_CURRENT_SOURCE_DIR}/gl_tests/*")
add_test_target(gl_tests FILES ${GL_TESTS_FILES} DEPS gp)

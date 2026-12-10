set(SOLUTION_FOLDER ai)

add_subdirectory(ai_common)
add_subdirectory(ai_pong)

if(NOT EMSCRIPTEN)
  add_subdirectory(${TESTS_DIRECTORY})
endif()

add_retro_program(retro_006_stl_viewer)

# The models go next to the program as they are, also in the web build, where
# each one is downloaded when it is chosen.
add_custom_command(
  TARGET retro_006_stl_viewer
  POST_BUILD
  COMMAND
    ${CMAKE_COMMAND} -E copy_directory_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/models"
    "$<TARGET_FILE_DIR:retro_006_stl_viewer>/models")

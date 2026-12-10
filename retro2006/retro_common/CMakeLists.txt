# What the programs share: drawing in the manner of the fixed pipeline, the
# solids, the Koch snowflake, the snowfall and the scene base class.
file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_library(retro_common STATIC ${SRC_FILES})

target_include_directories(
  retro_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(retro_common PUBLIC demo_kit)

configure_sandbox_target(retro_common FILES ${SRC_FILES})

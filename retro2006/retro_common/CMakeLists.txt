file(
  GLOB
  SRC_FILES
  CONFIGURE_DEPENDS
  *.cpp
  *.hpp
  include/*.h
  include/GL/*.h)

add_library(retro_common STATIC ${SRC_FILES})

target_include_directories(
  retro_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

target_link_libraries(retro_common PUBLIC gp imgui::imgui)

configure_sandbox_target(retro_common FILES ${SRC_FILES})

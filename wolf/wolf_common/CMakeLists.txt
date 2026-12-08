file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_library(wolf_common STATIC ${SRC_FILES})

target_include_directories(
  wolf_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(wolf_common PUBLIC gp)

configure_sandbox_target(wolf_common FILES ${SRC_FILES})

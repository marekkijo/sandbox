file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_library(ai_common STATIC ${SRC_FILES})

target_include_directories(
  ai_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(ai_common PUBLIC gp)

configure_sandbox_target(ai_common FILES ${SRC_FILES})

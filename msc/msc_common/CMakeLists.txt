file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_library(msc_common STATIC ${SRC_FILES})

target_include_directories(
  msc_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

find_package(Stb REQUIRED)
target_include_directories(msc_common PRIVATE ${Stb_INCLUDE_DIR})

target_link_libraries(msc_common PUBLIC demo_kit)

configure_sandbox_target(msc_common FILES ${SRC_FILES})

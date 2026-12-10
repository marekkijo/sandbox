file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_library(streaming_common STATIC ${SRC_FILES})

target_include_directories(
  streaming_common PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

find_package(libyuv CONFIG REQUIRED)

target_link_libraries(
  streaming_common
  PUBLIC gp gp_ffmpeg gp_json
  PRIVATE yuv)

target_compile_definitions(
  streaming_common
  PUBLIC $<$<BOOL:${STREAMING_PIPELINE_STATS}>:STREAMING_PIPELINE_STATS>)

configure_sandbox_target(streaming_common FILES ${SRC_FILES})

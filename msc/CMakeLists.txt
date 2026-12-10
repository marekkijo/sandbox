set(SOLUTION_FOLDER msc)
# Adds a demo executable from the sources and shaders in the current directory.
# DATA lists the directories of msc/data the demo loads files from; only those
# are packaged with it. WEB_DATA, when given, replaces DATA in the web build:
# there the cube maps that are not packaged are fetched from the page when they
# are picked (see msc_common/environment_map.cpp). Also used by demos outside
# this directory that build on msc_common.
function(add_msc_demo target_name)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "" "DATA;WEB_DATA")
  if(EMSCRIPTEN AND (DEFINED ARG_WEB_DATA OR "WEB_DATA" IN_LIST
                                               ARG_KEYWORDS_MISSING_VALUES))
    set(ARG_DATA ${ARG_WEB_DATA})
  endif()
  set(MSC_DATA_DIR ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/data)
  set(MSC_COMMON_SHADERS_DIR
      ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/msc_common/shaders)

  file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

  add_executable(${target_name} ${SRC_FILES})
  target_link_libraries(${target_name} msc_common)
  if(EMSCRIPTEN)
    target_link_options(${target_name} PRIVATE "-sALLOW_MEMORY_GROWTH=1")
  endif()

  foreach(directory IN LISTS ARG_DATA)
    add_target_resources(${target_name} RESOURCES ${MSC_DATA_DIR}/${directory}
                         DESTINATIONS data/${directory})
  endforeach()
  add_target_resources(
    ${target_name}
    RESOURCES
    shaders
    ${MSC_COMMON_SHADERS_DIR}
    DESTINATIONS
    shaders
    shaders/common
    COPY_IF_DIFFERENT)

  configure_sandbox_target(${target_name} FILES ${SRC_FILES})
endfunction()

add_subdirectory(msc_bump_mapping)
add_subdirectory(msc_common)
add_subdirectory(msc_depth_of_field)
add_subdirectory(msc_dispersion)
add_subdirectory(msc_dynamic_texture)
add_subdirectory(msc_fresnel)
add_subdirectory(msc_lighting)
add_subdirectory(msc_reflection)
add_subdirectory(msc_refraction)
add_subdirectory(msc_vertex_animation)

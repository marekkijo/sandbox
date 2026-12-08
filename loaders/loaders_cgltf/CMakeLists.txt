file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(loaders_cgltf ${SRC_FILES})

target_link_libraries(loaders_cgltf gp)
target_link_libraries(loaders_cgltf Boost::program_options)
target_include_directories(loaders_cgltf PRIVATE ${CGLTF_INCLUDE_DIRS})

if(EMSCRIPTEN)
  target_link_options(loaders_cgltf PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

add_target_resources(loaders_cgltf RESOURCES data)
add_target_resources(loaders_cgltf RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(loaders_cgltf FILES ${SRC_FILES})

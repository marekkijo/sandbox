file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(loaders_assimp ${SRC_FILES})

target_link_libraries(loaders_assimp gp)
target_link_libraries(loaders_assimp Boost::program_options)
target_link_libraries(loaders_assimp assimp::assimp)

if(EMSCRIPTEN)
  target_link_options(loaders_assimp PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

add_target_resources(loaders_assimp RESOURCES data)
add_target_resources(loaders_assimp RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(loaders_assimp FILES ${SRC_FILES})

file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(wolf_sprite_voxelizer ${SRC_FILES})

target_link_libraries(wolf_sprite_voxelizer wolf_common demo_kit)
target_link_libraries(wolf_sprite_voxelizer Boost::program_options)

if(EMSCRIPTEN)
  target_link_options(wolf_sprite_voxelizer PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

add_target_resources(wolf_sprite_voxelizer RESOURCES ${DATA_DIR} DESTINATIONS
                     data)
add_target_resources(wolf_sprite_voxelizer RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(wolf_sprite_voxelizer FILES ${SRC_FILES})

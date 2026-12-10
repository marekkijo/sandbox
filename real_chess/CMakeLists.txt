set(SOLUTION_FOLDER real_chess)

file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)
file(
  GLOB
  ORIGINAL_FILES
  CONFIGURE_DEPENDS
  cheng/*.cpp
  cheng/*.h)

add_executable(real_chess ${SRC_FILES} ${ORIGINAL_FILES})
target_link_libraries(real_chess gp demo_kit tweener)
target_include_directories(real_chess PRIVATE ${CGLTF_INCLUDE_DIRS})
if(EMSCRIPTEN)
  target_link_options(real_chess PRIVATE "-sALLOW_MEMORY_GROWTH=1")
endif()

# The engine is the code from 2010: keep the warnings of
# today's compilers about it quiet, and allow its narrowing brace initializers.
# The engine searches on the main thread between frames, so it is optimized even
# in debug builds.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set_source_files_properties(
    ${ORIGINAL_FILES} PROPERTIES COMPILE_OPTIONS "-w;-Wno-c++11-narrowing;-O2")
elseif(NOT MSVC)
  set_source_files_properties(
    ${ORIGINAL_FILES} PROPERTIES COMPILE_OPTIONS "-w;-Wno-narrowing;-O2")
endif()

# cgltf, compiled here: not our code either.
if(NOT MSVC)
  set_source_files_properties(cgltf_impl.cpp PROPERTIES COMPILE_OPTIONS "-w")
endif()

add_target_resources(real_chess RESOURCES data DESTINATIONS data)
add_target_resources(real_chess RESOURCES shaders COPY_IF_DIFFERENT)

configure_sandbox_target(real_chess FILES ${SRC_FILES} ${ORIGINAL_FILES}
                         SOURCE_TREE ${CMAKE_CURRENT_SOURCE_DIR})

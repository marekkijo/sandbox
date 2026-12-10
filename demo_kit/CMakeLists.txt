set(SOLUTION_FOLDER demo_kit)

# What the demos share: the controls of a demo (keys, the panel of the desktop
# build, the web page), mouse and touch gestures, and the scene base classes.
set(SRC_FILES
    bridge.cpp
    bridge.hpp
    controls.cpp
    controls.hpp
    gestures.cpp
    gestures.hpp
    host.cpp
    host.hpp
    orbit_camera.cpp
    orbit_camera.hpp
    panel.hpp
    scene.cpp
    scene.hpp
    scene_2d.cpp
    scene_2d.hpp
    walk_input.cpp
    walk_input.hpp)

if(EMSCRIPTEN)
  list(APPEND SRC_FILES panel_none.cpp)
else()
  list(APPEND SRC_FILES panel_imgui.cpp)
endif()

add_library(demo_kit STATIC ${SRC_FILES})

target_include_directories(
  demo_kit PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>)

target_link_libraries(demo_kit PUBLIC gp)
target_link_libraries(demo_kit PRIVATE nlohmann_json::nlohmann_json)
if(NOT EMSCRIPTEN)
  target_link_libraries(demo_kit PRIVATE imgui::imgui)
endif()

configure_sandbox_target(demo_kit FILES ${SRC_FILES})

if(NOT EMSCRIPTEN)
  add_subdirectory(${TESTS_DIRECTORY})
endif()

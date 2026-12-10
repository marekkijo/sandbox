# The game, the learning methods and their statistics, without any window or
# rendering: used by the app and the tests.
file(GLOB CORE_FILES CONFIGURE_DEPENDS core/*.cpp core/*.hpp)

add_library(ai_pong_core STATIC ${CORE_FILES})
target_include_directories(
  ai_pong_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>)
target_link_libraries(ai_pong_core PUBLIC ai_common)
configure_sandbox_target(ai_pong_core FILES ${CORE_FILES} SOURCE_TREE
                         ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)

add_executable(ai_pong ${SRC_FILES})

target_link_libraries(ai_pong ai_pong_core)
target_link_libraries(ai_pong Boost::program_options)

add_target_resources(ai_pong RESOURCES data)

configure_sandbox_target(ai_pong FILES ${SRC_FILES})

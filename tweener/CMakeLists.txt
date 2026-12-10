set(SOLUTION_FOLDER tweener)

# The easing library of RealChess (2010), as it was written: used by real_chess
# and shown by tweener_demo.
file(GLOB TWEENER_FILES CONFIGURE_DEPENDS tweener/*.cpp tweener/*.h)

add_library(tweener STATIC ${TWEENER_FILES})
target_include_directories(tweener
                           PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>)
# The code from 2010: keep the warnings of today's compilers about it quiet.
if(NOT MSVC)
  target_compile_options(tweener PRIVATE -w)
endif()
set_target_properties(tweener PROPERTIES FOLDER ${SOLUTION_FOLDER})
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${TWEENER_FILES})

add_subdirectory(tweener_demo)

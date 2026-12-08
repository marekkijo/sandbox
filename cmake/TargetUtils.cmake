#[=======================================================================[.rst:
TargetUtils
-----------

Common configuration shared by all project targets.

.. command:: configure_sandbox_target

  Apply the project-wide settings to a library or executable target.

  .. code-block:: cmake

    configure_sandbox_target(<target-name>
                             FILES <file1> [<file2> ...]
                             [SOURCE_TREE <dir>]
                             [FOLDER <folder>])

  ``<target-name>``
    The target to configure (required, first argument).

  ``FILES <file1> [<file2> ...]``
    Source files of the target, used for IDE source grouping (required).

  ``SOURCE_TREE <dir>``
    Group the files by their directory structure under ``<dir>`` instead of
    putting them all in the ``${SOURCE_GROUP_LABEL}`` group (optional).

  ``FOLDER <folder>``
    IDE folder of the target (optional, defaults to ``${SOLUTION_FOLDER}``).

  **What it configures:**

  * Compiler warnings for the target's own sources (``-Wall -Wextra`` or
    ``/W4``), not propagated to dependents
  * IDE folder and source groups
  * Visual Studio debugger working directory for executables

  **Example:**

  .. code-block:: cmake

    file(GLOB SRC_FILES CONFIGURE_DEPENDS *.cpp *.hpp)
    add_executable(my_app ${SRC_FILES})
    target_link_libraries(my_app PRIVATE gp)
    configure_sandbox_target(my_app FILES ${SRC_FILES})

#]=======================================================================]

function(configure_sandbox_target target_name)
  cmake_parse_arguments(PARSE_ARGV 1 ARG "" "SOURCE_TREE;FOLDER" "FILES")

  if(NOT TARGET ${target_name})
    message(
      FATAL_ERROR
        "configure_sandbox_target: target '${target_name}' does not exist")
  endif()

  if(NOT ARG_FILES)
    message(FATAL_ERROR "configure_sandbox_target: FILES argument is required")
  endif()

  if(NOT ARG_FOLDER)
    set(ARG_FOLDER ${SOLUTION_FOLDER})
  endif()

  target_compile_options(
    ${target_name} PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/W4>
                           $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra>)

  set_target_properties(${target_name} PROPERTIES FOLDER ${ARG_FOLDER})

  get_target_property(target_type ${target_name} TYPE)
  if(target_type STREQUAL "EXECUTABLE")
    set_target_properties(
      ${target_name} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY
                                $<TARGET_FILE_DIR:${target_name}>)
  endif()

  if(ARG_SOURCE_TREE)
    source_group(TREE ${ARG_SOURCE_TREE} FILES ${ARG_FILES})
  else()
    source_group(${SOURCE_GROUP_LABEL} FILES ${ARG_FILES})
  endif()
endfunction()

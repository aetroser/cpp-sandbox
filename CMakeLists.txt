cmake_minimum_required(VERSION 3.21)   # 3.21 for CMakePresets.json version 3
project(cpp_sandbox LANGUAGES C CXX)     # C too: some exercises (e.g. PPI) are plain C

if(NOT DEFINED CMAKE_CXX_STANDARD)       # lets a preset / -D override it
  set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT DEFINED CMAKE_C_STANDARD)
  set(CMAKE_C_STANDARD 17)
endif()
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clang-tidy, clangd and other tools

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Warnings, hardening, sanitizers, static analysis, fuzzing.
include("${CMAKE_CURRENT_LIST_DIR}/cmake/ProjectOptions.cmake")

# ---------------------------------------------------------------------------
# Layout
#
#   exercises/<ID>-<name>/*.cpp|*.c   one executable per folder (C, C++ or mixed).
#                                 <ID> = 3 hex digits, e.g. 00F.
#                                 If several files in the folder define main()
#                                 (e.g. zad1.c, zad2.c, zad3.c), each of them becomes
#                                 its own executable <ID>-<name>-<file>, linked with
#                                 the folder's files that have no main().
#   exercises/<ID>-<name>/deps.cmake   optional; runs with ${name} and ${dir} set,
#                                 e.g.  target_link_libraries(${name} PRIVATE libs::mathx)
#                                 (with several main()s it runs once per executable)
#   libs/<name>/                  code shared between exercises (the "prerequisites").
#                                 *.cpp/*.c -> static library, headers only -> header-only.
#                                 Include as <name/file.hpp>; link as libs::<name>.
#
# Build and run ONE exercise (its libs are built, nothing else):
#   cmake --build --preset <preset> --target run-00F       # build + run
#   cmake --build --preset <preset> --target build-00F     # build only
#   cmake --build --preset <preset> --target run-00F-zad2  # one of several main()s
# A bare `cmake --build --preset <preset>` builds every exercise.
# In Visual Studio: startup item "Current Document" + F5 runs the exercise whose
# file is open in the editor.
# ---------------------------------------------------------------------------

# Shared libraries ----------------------------------------------------------
file(GLOB lib_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/libs/*")
foreach(dir IN LISTS lib_dirs)
  if(NOT IS_DIRECTORY "${dir}")
    continue()
  endif()

  get_filename_component(lib "${dir}" NAME)
  file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp" "${dir}/*.c")
  if(srcs)
    add_library(${lib} STATIC ${srcs})
    target_include_directories(${lib} PUBLIC "${PROJECT_SOURCE_DIR}/libs")
    sandbox_apply_options(${lib})
  else()
    add_library(${lib} INTERFACE)
    target_include_directories(${lib} INTERFACE "${PROJECT_SOURCE_DIR}/libs")
  endif()
  # The :: name makes a typo in target_link_libraries a configure-time error
  # instead of a silent "-lmathxx" link failure.
  add_library(libs::${lib} ALIAS ${lib})
endforeach()

# Exercises -----------------------------------------------------------------

# One executable <name> with targets build-<id> / run-<id>, from the given sources.
function(sandbox_add_exercise name id dir)
  add_executable(${name} ${ARGN})
  sandbox_apply_options(${name})

  # build-<ID>: build only this exercise (+ the libs it links).
  add_custom_target(build-${id})
  add_dependencies(build-${id} ${name})

  # run-<ID>: build it, then run it from its own folder (so it can read files next
  # to main.cpp), with the sanitizer run-time options set. Never add the ALL
  # keyword here: a plain build would then RUN every exercise.
  add_custom_target(run-${id}
    COMMAND ${CMAKE_COMMAND} -E env ${SANDBOX_RUN_ENV} "$<TARGET_FILE:${name}>"
    WORKING_DIRECTORY "${dir}"
    USES_TERMINAL
    VERBATIM)
  add_dependencies(run-${id} ${name})

  # Optional per-exercise setup: link libs/, SFML, ... ${name} and ${dir} are available.
  if(EXISTS "${dir}/deps.cmake")
    include("${dir}/deps.cmake")
  endif()
endfunction()

# Crude but sufficient: a line that starts with "int main(", "auto main(" or "void main(".
function(_sandbox_has_main out file)
  file(STRINGS "${file}" hits REGEX "^[ \t]*(int|auto|void)[ \t]+main[ \t]*\\(")
  if(hits)
    set(${out} TRUE PARENT_SCOPE)
  else()
    set(${out} FALSE PARENT_SCOPE)
  endif()
endfunction()

# Folder names ending in "-fuzz" become libFuzzer targets (Clang only; skipped elsewhere).
file(GLOB exercise_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/exercises/*")
set(seen_ids "")
foreach(dir IN LISTS exercise_dirs)
  if(NOT IS_DIRECTORY "${dir}")
    continue()
  endif()

  get_filename_component(name "${dir}" NAME)
  file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp" "${dir}/*.c")
  if(NOT srcs)
    continue()
  endif()
  # Headers are listed only so Visual Studio knows which exercise they belong to.
  file(GLOB hdrs CONFIGURE_DEPENDS "${dir}/*.h" "${dir}/*.hpp")

  if(NOT name MATCHES "^([0-9A-F][0-9A-F][0-9A-F])-.+")
    message(FATAL_ERROR "exercises/${name}: folder names must look like 00F-some-name "
                        "(three hex digits in CAPITALS, a dash, a name)")
  endif()
  set(id "${CMAKE_MATCH_1}")
  if(id IN_LIST seen_ids)
    message(FATAL_ERROR "exercises/${name}: another exercise already uses ID ${id}")
  endif()
  list(APPEND seen_ids "${id}")

  if(name MATCHES "-fuzz$")
    if(NOT SANDBOX_CAN_FUZZ)
      message(STATUS "Skipping ${name}: fuzz targets need Clang + libFuzzer (use a linux-clang-* preset)")
      continue()
    endif()
    add_executable(${name} ${srcs} ${hdrs})
    sandbox_make_fuzzer(${name})
    add_custom_target(build-${id})
    add_dependencies(build-${id} ${name})
    if(EXISTS "${dir}/deps.cmake")
      include("${dir}/deps.cmake")
    endif()
    continue()
  endif()

  set(mains "")
  set(others "")
  foreach(src IN LISTS srcs)
    _sandbox_has_main(has_main "${src}")
    if(has_main)
      list(APPEND mains "${src}")
    else()
      list(APPEND others "${src}")
    endif()
  endforeach()

  list(LENGTH mains n_mains)
  if(n_mains LESS_EQUAL 1)
    # The usual case: the whole folder is one program.
    sandbox_add_exercise(${name} ${id} "${dir}" ${srcs} ${hdrs})
  else()
    # Several independent programs in one folder: <name>-<file>, build-<ID>-<file>, ...
    foreach(src IN LISTS mains)
      get_filename_component(stem "${src}" NAME_WE)
      string(REGEX REPLACE "[^A-Za-z0-9_-]" "_" stem "${stem}")
      sandbox_add_exercise(${name}-${stem} ${id}-${stem} "${dir}" "${src}" ${others} ${hdrs})
    endforeach()
  endif()
endforeach()

cmake_minimum_required(VERSION 3.21)   # 3.21 for CMakePresets.json version 3
project(cpp_sandbox LANGUAGES CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)       # lets a preset / -D override it
  set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # for clang-tidy, clangd and other tools

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Warnings, hardening, sanitizers, static analysis, fuzzing.
include("${CMAKE_CURRENT_LIST_DIR}/cmake/ProjectOptions.cmake")

# ---------------------------------------------------------------------------
# Layout
#
#   exercises/<ID>-<name>/*.cpp   one executable per folder, so exactly ONE
#                                 main() per folder. <ID> = 3 hex digits, e.g. 00F.
#   exercises/<ID>-<name>/deps.cmake   optional; runs with ${name} and ${dir} set,
#                                 e.g.  target_link_libraries(${name} PRIVATE libs::mathx)
#   libs/<name>/                  code shared between exercises (the "prerequisites").
#                                 *.cpp -> static library, headers only -> header-only.
#                                 Include as <name/file.hpp>; link as libs::<name>.
#
# Build and run ONE exercise (its libs are built, nothing else):
#   cmake --build --preset <preset> --target run-00F     # build + run
#   cmake --build --preset <preset> --target build-00F   # build only
# A bare `cmake --build --preset <preset>` builds every exercise.
# ---------------------------------------------------------------------------

# Shared libraries ----------------------------------------------------------
file(GLOB lib_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/libs/*")
foreach(dir IN LISTS lib_dirs)
  if(NOT IS_DIRECTORY "${dir}")
    continue()
  endif()

  get_filename_component(lib "${dir}" NAME)
  file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp")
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
# Folder names ending in "-fuzz" become libFuzzer targets (Clang only; skipped elsewhere).
file(GLOB exercise_dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/exercises/*")
set(seen_ids "")
foreach(dir IN LISTS exercise_dirs)
  if(NOT IS_DIRECTORY "${dir}")
    continue()
  endif()

  get_filename_component(name "${dir}" NAME)
  file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp")
  if(NOT srcs)
    continue()
  endif()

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
    add_executable(${name} ${srcs})
    sandbox_make_fuzzer(${name})
    add_custom_target(build-${id})
    add_dependencies(build-${id} ${name})
  else()
    add_executable(${name} ${srcs})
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
  endif()

  # Optional per-exercise setup: link libs/, SFML, ... ${name} and ${dir} are available.
  if(EXISTS "${dir}/deps.cmake")
    include("${dir}/deps.cmake")
  endif()
endforeach()

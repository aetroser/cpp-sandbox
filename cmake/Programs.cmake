# cmake/Programs.cmake
#
# Turns the source files into targets (the rules are described in CMakeLists.txt).
#
#   sandbox_add_libs(<dir>)          every subfolder of <dir> becomes a library libs::<name>
#   sandbox_add_programs(<dir>...)   every file with main() becomes a program
#   sandbox_use(<file|lib>...)       only in <program>.cmake: extra sources and libraries
#
# Everything is EXCLUDE_FROM_ALL, so a build compiles only the target you ask for
# and the files that target needs.

include_guard(GLOBAL)

# The way to compile all programs at once.
add_custom_target(everything)

function(sandbox_add_libs root)
  file(GLOB dirs LIST_DIRECTORIES true CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/${root}/*")
  foreach(dir IN LISTS dirs)
    if(NOT IS_DIRECTORY "${dir}")
      continue()
    endif()

    get_filename_component(lib "${dir}" NAME)
    file(GLOB srcs CONFIGURE_DEPENDS "${dir}/*.cpp" "${dir}/*.c")
    if(srcs)
      add_library(${lib} STATIC EXCLUDE_FROM_ALL ${srcs})
      add_dependencies(everything ${lib})
      target_include_directories(${lib} PUBLIC "${PROJECT_SOURCE_DIR}/${root}")
      sandbox_apply_options(${lib})
    else()
      add_library(${lib} INTERFACE)
      target_include_directories(${lib} INTERFACE "${PROJECT_SOURCE_DIR}/${root}")
    endif()
    # The :: name makes a typo a configure-time error instead of a "-lmathxx" link failure.
    add_library(libs::${lib} ALIAS ${lib})
  endforeach()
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

# Extra sources and libraries of one program. Call it from <program>.cmake, which is
# included by _sandbox_add_program, so ${name} and ${dir} are known here.
function(sandbox_use)
  foreach(item IN LISTS ARGN)
    if(item MATCHES "::")
      if(NOT TARGET ${item})
        message(FATAL_ERROR "${name}: there is no library ${item}")
      endif()
      target_link_libraries(${name} PRIVATE ${item})
      continue()
    endif()

    if(EXISTS "${dir}/${item}")
      get_filename_component(file "${dir}/${item}" ABSOLUTE)
    elseif(EXISTS "${PROJECT_SOURCE_DIR}/${item}")
      get_filename_component(file "${PROJECT_SOURCE_DIR}/${item}" ABSOLUTE)
    else()
      message(FATAL_ERROR "${name}: cannot find ${item} in ${dir} or in ${PROJECT_SOURCE_DIR}")
    endif()
    if(IS_DIRECTORY "${file}")
      message(FATAL_ERROR "${name}: ${item} is a folder, list its files")
    endif()
    _sandbox_has_main(has_main "${file}")
    if(has_main)
      message(FATAL_ERROR "${name}: ${item} has its own main(), so it cannot be a part of "
                          "another program. Move the shared code to a file without main().")
    endif()
    target_sources(${name} PRIVATE "${file}")
    set_property(GLOBAL APPEND PROPERTY SANDBOX_USED_FILES "${file}")
  endforeach()
endfunction()

# One executable <name> from the main file <src> and, for a folder with main.cpp, its
# other files.
function(_sandbox_add_program name src)
  get_filename_component(dir "${src}" DIRECTORY)
  get_filename_component(stem "${src}" NAME_WLE)

  # Windows file names ignore case, so R001 and r001 would overwrite each other.
  string(TOLOWER "${name}" key)
  get_property(other GLOBAL PROPERTY SANDBOX_PROGRAM_${key})
  if(other)
    message(FATAL_ERROR "Two programs would be called ${name}:\n  ${other}\n  ${src}\nRename one.")
  endif()
  set_property(GLOBAL PROPERTY SANDBOX_PROGRAM_${key} "${src}")

  add_executable(${name} EXCLUDE_FROM_ALL "${src}" ${ARGN})
  add_dependencies(everything ${name})
  target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}")

  if(stem MATCHES "-fuzz$")
    sandbox_make_fuzzer(${name})
  else()
    sandbox_apply_options(${name})
  endif()
  if(src MATCHES "/learncpp/")
    target_link_libraries(${name} PRIVATE sandbox_tutorial_code)   # after the warnings
  endif()

  # run-<name>: build it, then run it from its own folder (so it can read files next to
  # the source), with the sanitizer run-time options set. Never add the ALL keyword here:
  # a plain build would then RUN every program.
  add_custom_target(run-${name}
    COMMAND ${CMAKE_COMMAND} -E env ${SANDBOX_RUN_ENV} "$<TARGET_FILE:${name}>"
    WORKING_DIRECTORY "${dir}"
    USES_TERMINAL
    VERBATIM)
  add_dependencies(run-${name} ${name})

  if(EXISTS "${dir}/${stem}.cmake")
    include("${dir}/${stem}.cmake")
  endif()
endfunction()

# Call it once, with all the folders: it checks at the end which files nobody uses.
function(sandbox_add_programs)
  set(loose "")
  foreach(top IN LISTS ARGN)
    # *.cmake is listed so that adding or removing one is noticed by the next build.
    file(GLOB_RECURSE found RELATIVE "${PROJECT_SOURCE_DIR}" CONFIGURE_DEPENDS
         "${PROJECT_SOURCE_DIR}/${top}/*.cpp" "${PROJECT_SOURCE_DIR}/${top}/*.c"
         "${PROJECT_SOURCE_DIR}/${top}/*.cmake")
    list(FILTER found EXCLUDE REGEX "/(out|build|CMakeFiles)/")   # build trees left inside
    set(setups "${found}")
    list(FILTER setups INCLUDE REGEX "\\.cmake$")
    list(FILTER found INCLUDE REGEX "\\.(cpp|c)$")

    # Pass 1: which files are programs, which folders are one program (they have main.cpp)?
    set(programs "")
    set(parts "")
    set(whole_folders "")
    foreach(file IN LISTS found)
      set(src "${PROJECT_SOURCE_DIR}/${file}")
      get_filename_component(stem "${file}" NAME_WLE)
      get_filename_component(folder "${file}" DIRECTORY)
      _sandbox_has_main(has_main "${src}")
      if(has_main)
        list(APPEND programs "${file}")
        if(stem STREQUAL "main" AND NOT folder STREQUAL top)
          list(APPEND whole_folders "${folder}")
        endif()
      elseif(stem MATCHES "-fuzz$")
        if(SANDBOX_CAN_FUZZ)
          list(APPEND programs "${file}")
        else()
          message(STATUS "Skipping ${file}: fuzz targets need Clang + libFuzzer (use a linux-clang-* preset)")
        endif()
      else()
        list(APPEND parts "${file}")
      endif()
    endforeach()

    # Pass 2: files without main() belong to the program of their folder, if it is one.
    foreach(file IN LISTS parts)
      get_filename_component(folder "${file}" DIRECTORY)
      if(folder IN_LIST whole_folders)
        list(APPEND parts_of_${folder} "${PROJECT_SOURCE_DIR}/${file}")
      else()
        list(APPEND loose "${PROJECT_SOURCE_DIR}/${file}")
      endif()
    endforeach()

    foreach(file IN LISTS programs)
      get_filename_component(stem "${file}" NAME_WLE)            # 1.5.cpp -> 1.5
      get_filename_component(folder "${file}" DIRECTORY)
      if(stem STREQUAL "main" AND folder IN_LIST whole_folders)
        set(name "${folder}")
      else()
        set(name "${folder}-${stem}")
      endif()
      string(REGEX REPLACE "[^A-Za-z0-9_-]+" "-" name "${name}")
      _sandbox_add_program(${name} "${PROJECT_SOURCE_DIR}/${file}" ${parts_of_${folder}})
    endforeach()

    foreach(file IN LISTS setups)
      string(REGEX REPLACE "\\.cmake$" "" base "${file}")
      if(NOT "${base}.cpp" IN_LIST programs AND NOT "${base}.c" IN_LIST programs)
        message(WARNING "${file} does nothing: there is no program ${base}.cpp or ${base}.c")
      endif()
    endforeach()
  endforeach()

  get_property(used GLOBAL PROPERTY SANDBOX_USED_FILES)
  foreach(src IN LISTS loose)
    if(NOT src IN_LIST used)
      # Maybe a new file that gets its main() later: re-run CMake when it changes.
      set_property(DIRECTORY "${PROJECT_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${src}")
      message(STATUS "Not compiled: ${src} has no main() and no program uses it")
    endif()
  endforeach()
endfunction()

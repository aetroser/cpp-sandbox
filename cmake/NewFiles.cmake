# cmake/NewFiles.cmake
#
#   sandbox_fill_new_files(<dir>...)   gives every NEW .cpp and .hpp file its header comment,
#                                      and a .hpp file also its include guard
#
# "New" means blank, or with nothing but the "#pragma once" that Visual Studio puts into a
# new header. A file with any other content is never touched. The text comes from
# cmake/templates/, the author from SANDBOX_AUTHOR in CMakeLists.txt.

include_guard(GLOBAL)

set(_SANDBOX_TEMPLATE_DIR "${CMAKE_CURRENT_LIST_DIR}/templates")

# workbook/2d-vec+math.hpp -> WORKBOOK_2D_VEC_MATH_HPP
#
# The whole path is used, because two headers with the same guard cannot be included
# together. The result never has "__" or a leading "_": C++ reserves such names.
function(_sandbox_guard_name out file)
  set(guard "${file}")
  set(polish ą ć ę ł ń ó ś ź ż Ą Ć Ę Ł Ń Ó Ś Ź Ż)
  set(ascii  a c e l n o s z z A C E L N O S Z Z)
  foreach(from to IN ZIP_LISTS polish ascii)
    string(REPLACE "${from}" "${to}" guard "${guard}")
  endforeach()
  string(REGEX REPLACE "[^A-Za-z0-9]+" "_" guard "${guard}")
  string(REGEX REPLACE "^_|_$" "" guard "${guard}")
  string(TOUPPER "${guard}" guard)
  if(guard MATCHES "^[0-9]")            # a macro name cannot start with a digit
    string(PREPEND guard "FILE_")
  endif()
  set(${out} "${guard}" PARENT_SCOPE)
endfunction()

function(_sandbox_is_new out path)
  set(${out} FALSE PARENT_SCOPE)
  file(SIZE "${path}" size)
  if(size GREATER 64)                   # most files: no need to read them
    return()
  endif()
  file(READ "${path}" text)
  string(ASCII 239 187 191 bom)         # UTF-8 byte order mark
  string(REPLACE "${bom}" "" text "${text}")
  string(STRIP "${text}" text)
  if(text STREQUAL "" OR text STREQUAL "#pragma once")
    set(${out} TRUE PARENT_SCOPE)
  endif()
endfunction()

function(sandbox_fill_new_files)
  string(TIMESTAMP FILE_DATE "%Y-%m-%d")
  string(TIMESTAMP FILE_YEAR "%Y")
  if(CMAKE_HOST_WIN32)
    set(newline CRLF)
  else()
    set(newline LF)
  endif()

  foreach(top IN LISTS ARGN)
    file(GLOB_RECURSE found RELATIVE "${PROJECT_SOURCE_DIR}" CONFIGURE_DEPENDS
         "${PROJECT_SOURCE_DIR}/${top}/*.cpp" "${PROJECT_SOURCE_DIR}/${top}/*.hpp")
    list(FILTER found EXCLUDE REGEX "/(out|build|CMakeFiles)/")
    foreach(file IN LISTS found)
      set(path "${PROJECT_SOURCE_DIR}/${file}")
      _sandbox_is_new(is_new "${path}")
      if(NOT is_new)
        continue()
      endif()

      get_filename_component(FILE_NAME "${file}" NAME)
      _sandbox_guard_name(FILE_GUARD "${file}")
      if(file MATCHES "\\.hpp$")
        file(READ "${_SANDBOX_TEMPLATE_DIR}/header.hpp.in" template)
      else()
        file(READ "${_SANDBOX_TEMPLATE_DIR}/source.cpp.in" template)
      endif()
      file(CONFIGURE OUTPUT "${path}" CONTENT "${template}" @ONLY NEWLINE_STYLE ${newline})
      message(STATUS "New file: ${file} got its header comment")
    endforeach()
  endforeach()
endfunction()

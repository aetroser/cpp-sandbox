cmake_minimum_required(VERSION 3.21)   # 3.21 for CMakePresets.json version 3
project(cpp_sandbox LANGUAGES C CXX)     # C too: ppi/ is plain C

if(NOT DEFINED CMAKE_CXX_STANDARD)       # lets a preset / -D override it
  # C++26 where both CMake and the compiler know it, otherwise C++23 (the minimum).
  if("cxx_std_26" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
    set(CMAKE_CXX_STANDARD 26)
  else()
    set(CMAKE_CXX_STANDARD 23)
  endif()
endif()
message(STATUS "C++ standard: C++${CMAKE_CXX_STANDARD} (${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION})")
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

# ---------------------------------------------------------------------------
# Layout: one .cpp/.c file with main() = one program
#
#   learncpp/05/5a-slowo.cpp         -> learncpp-05-5a-slowo
#   workbook/R001.cpp                -> workbook-R001
#   learncpp/02/2-tower/main.cpp     -> learncpp-02-2-tower. A main.cpp turns its folder
#                                       into one program: the other files there that have
#                                       no main() are linked in automatically.
#   anywhere/some-fuzz.cpp           -> libFuzzer target (Clang only), no main()
#
# A program that needs .cpp files from other places lists them in a file with the same
# name and the extension .cmake, e.g. learncpp/05/5a-slowo.cmake:
#
#   sandbox_use(helper.cpp workbook/numbers.cpp libs::mathx)
#
# Paths start at the program's own folder or at the root of the repo. Any other CMake
# command works there too; ${name} is the program: target_link_libraries(${name} PRIVATE tbb).
# Headers need no entry: #include "workbook/numbers.h" works from every program.
#
#   libs/<name>/                     code shared by many programs, compiled once.
#                                    *.cpp/*.c -> static library, headers only -> header-only.
#                                    Include as <name/file.hpp>; link as libs::<name>.
#
# Building compiles only what you ask for:
#   cmake --build --preset <preset> --target learncpp-05-5a-slowo      # compile one program
#   cmake --build --preset <preset> --target run-learncpp-05-5a-slowo  # ... and run it
#   cmake --build --preset <preset> --target everything                # compile them all
# A bare `cmake --build --preset <preset>` (Build All in Visual Studio) compiles
# nothing: it only refreshes the list of programs after you add a file, and gives new
# empty files their header comment.
# In Visual Studio: pick the program (e.g. learncpp-00-1.exe) in the startup item list
# next to the green arrow, then F5 builds and runs only that one. Do not use "Current
# Document": here it builds "all" and stops with "Target missing executable".
# ---------------------------------------------------------------------------

include("${CMAKE_CURRENT_LIST_DIR}/cmake/ProjectOptions.cmake")   # warnings, sanitizers, ...
include("${CMAKE_CURRENT_LIST_DIR}/cmake/NewFiles.cmake")         # header comments for new files
include("${CMAKE_CURRENT_LIST_DIR}/cmake/Programs.cmake")         # finds the programs

# Folders with programs. A new one needs only its name added here.
set(SANDBOX_FOLDERS learncpp workbook ppi misc)

# New, still empty .cpp and .hpp files get a header comment (cmake/templates/). This has to
# run first: it changes the files that the two calls below read.
set(SANDBOX_AUTHOR "aetroser")
sandbox_fill_new_files(${SANDBOX_FOLDERS} libs)

sandbox_add_libs(libs)
sandbox_add_programs(${SANDBOX_FOLDERS})

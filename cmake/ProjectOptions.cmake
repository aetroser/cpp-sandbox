# cmake/ProjectOptions.cmake
#
# Warnings, hardening, sanitizers, static analysis and fuzzing for cpp-sandbox.
#
# Provides these INTERFACE targets:
#   sandbox_warnings    compile-time diagnostics
#   sandbox_hardening   run-time protections that do NOT hide bugs
#   sandbox_stl_checks  checked standard library (libstdc++ _GLIBCXX_DEBUG, opt-in)
#   sandbox_sanitizers  instrumentation (test builds)
#   sandbox_tutorial_code  relaxes one warning for tutorial code (learncpp/)
# and two helpers:
#   sandbox_apply_options(<target>)  for normal exercises and libs
#   sandbox_make_fuzzer(<target>)    for libFuzzer exercises (Clang, GNU-style driver only)
# and one variable for the run-<ID> targets:
#   SANDBOX_RUN_ENV                  sanitizer run-time options (ASAN_OPTIONS, ...)
#
# Hardening and sanitizers are ALTERNATIVES, not a stack. Several hardening
# flags (_FORTIFY_SOURCE, ...) conflict with or mask what the sanitizers are
# trying to detect, so hardening switches itself off whenever a sanitizer is on.
# Build and test both ways (see CMakePresets.json).
#
# Learning-repo rule: nothing here is allowed to make undefined behaviour
# "work". Flags that do exactly that live behind SANDBOX_MASK_UB (default OFF).

include_guard(GLOBAL)
include(CheckCXXCompilerFlag)
include(CheckCCompilerFlag)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(SANDBOX_WARNINGS_AS_ERRORS  "Treat warnings as errors (fine for a sandbox, not for shipped source)" ON)
option(SANDBOX_ENABLE_HARDENING    "Run-time hardening flags (auto-off when a sanitizer is on)"            ON)
option(SANDBOX_MASK_UB             "Production flags that make UB 'work' (-fno-delete-null-pointer-checks, -fno-strict-overflow, -fno-strict-aliasing, -ftrivial-auto-var-init=zero). They also silence GCC's -Wnull-dereference/-Wuse-after-free. Keep OFF while learning." OFF)
option(SANDBOX_STL_DEBUG           "libstdc++ _GLIBCXX_DEBUG: catches invalidated iterators, bad ranges... Changes std container ABI: fine for code built here, breaks prebuilt libs (e.g. vcpkg SFML)" OFF)
option(SANDBOX_MSVC_SPECTRE        "cl.exe: /Qspectre (needs the Spectre-mitigated libs installed)"        OFF)

option(SANDBOX_ENABLE_ASAN         "AddressSanitizer (GCC/Clang/cl.exe)"                                   OFF)
option(SANDBOX_ENABLE_UBSAN        "UndefinedBehaviorSanitizer (GCC/Clang)"                                OFF)
option(SANDBOX_ENABLE_LSAN         "LeakSanitizer (GCC/Clang on Linux; ASan already includes it)"          OFF)
option(SANDBOX_ENABLE_TSAN         "ThreadSanitizer (GCC/Clang; cannot be mixed with ASan/LSan/MSan)"      OFF)
option(SANDBOX_ENABLE_MSAN         "MemorySanitizer (Clang on Linux; needs an instrumented libc++)"        OFF)
option(SANDBOX_ENABLE_COVERAGE     "Coverage instrumentation (GCC/Clang)"                                  OFF)

option(SANDBOX_ENABLE_CLANG_TIDY   "Run clang-tidy during the build (config in .clang-tidy)"               OFF)
option(SANDBOX_ENABLE_CPPCHECK     "Run cppcheck during the build"                                         OFF)
option(SANDBOX_ENABLE_MSVC_ANALYZE "Run cl.exe /analyze during the build"                                  OFF)

# ---------------------------------------------------------------------------
# Compiler family
# ---------------------------------------------------------------------------
set(SANDBOX_IS_CL OFF)           # cl.exe
set(SANDBOX_IS_CLANGCL OFF)      # clang-cl
set(SANDBOX_IS_GNU_STYLE OFF)    # GCC, or Clang with the GNU-style driver
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
  set(SANDBOX_IS_CL ON)
elseif(MSVC)
  set(SANDBOX_IS_CLANGCL ON)
else()
  set(SANDBOX_IS_GNU_STYLE ON)
endif()

set(SANDBOX_CAN_FUZZ OFF)        # libFuzzer needs Clang (GCC has no equivalent)
if(SANDBOX_IS_GNU_STYLE AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  set(SANDBOX_CAN_FUZZ ON)
endif()

# Add each flag to <target> only if the compiler accepts it, so one list works
# across GCC/Clang versions and architectures (e.g. -mbranch-protection is
# AArch64-only, -fzero-init-padding-bits needs GCC 15). Skipped flags are
# collected and printed once at the end, so a silently dropped flag is visible.
#
# Each flag is checked separately for C++ and for C and applied per language, so
# C++-only warnings (-Wold-style-cast, -Wnon-virtual-dtor, ...) never reach .c files:
# GCC only warns about those for C, and -Werror would turn that into a build error.
set_property(GLOBAL PROPERTY SANDBOX_SKIPPED_FLAGS "")
set_property(GLOBAL PROPERTY SANDBOX_SKIPPED_C_FLAGS "")
function(_sandbox_add_flags target)
  foreach(flag IN LISTS ARGN)
    string(MAKE_C_IDENTIFIER "SANDBOX_HAS_${flag}" var)
    check_cxx_compiler_flag("${flag}" ${var})
    if(${var})
      target_compile_options(${target} INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:${flag}>")
    else()
      set_property(GLOBAL APPEND PROPERTY SANDBOX_SKIPPED_FLAGS "${flag}")
    endif()

    string(MAKE_C_IDENTIFIER "SANDBOX_C_HAS_${flag}" cvar)
    check_c_compiler_flag("${flag}" ${cvar})
    if(${cvar})
      target_compile_options(${target} INTERFACE "$<$<COMPILE_LANGUAGE:C>:${flag}>")
    else()
      set_property(GLOBAL APPEND PROPERTY SANDBOX_SKIPPED_C_FLAGS "${flag}")
    endif()
  endforeach()
endfunction()

# ---------------------------------------------------------------------------
# Warnings
# ---------------------------------------------------------------------------
add_library(sandbox_warnings INTERFACE)

if(SANDBOX_IS_CL)
  # Jason Turner's MSVC set (cpp-best-practices), plus UTF-8 and standard __cplusplus.
  # /Wall is deliberately not used: it is mostly noise from the standard library.
  # /permissive- and /Zc:__cplusplus are C++-only switches, so .c files don't get them.
  target_compile_options(sandbox_warnings INTERFACE
    /W4 /utf-8 /external:W0
    "$<$<COMPILE_LANGUAGE:CXX>:/permissive-;/Zc:__cplusplus>"
    /w14242 /w14254 /w14263 /w14265 /w14287 /we4289 /w14296 /w14311
    /w14545 /w14546 /w14547 /w14549 /w14555 /w14619 /w14640 /w14826
    /w14905 /w14906 /w14928)
  if(SANDBOX_WARNINGS_AS_ERRORS)
    target_compile_options(sandbox_warnings INTERFACE /WX)
  endif()
  if(SANDBOX_ENABLE_MSVC_ANALYZE)
    # /analyze:external- skips headers marked as external (SYSTEM / <> from vcpkg).
    target_compile_options(sandbox_warnings INTERFACE /analyze /analyze:external-)
  endif()

elseif(SANDBOX_IS_CLANGCL)
  message(STATUS "clang-cl detected: only /W4 is configured. Use the linux-clang-* presets for the full set.")
  target_compile_options(sandbox_warnings INTERFACE /W4)
  if(SANDBOX_WARNINGS_AS_ERRORS)
    target_compile_options(sandbox_warnings INTERFACE /WX)
  endif()

else()
  # Jason Turner's GCC/Clang set, plus the format/fallthrough/undef items from
  # the OpenSSF compiler hardening guide.
  _sandbox_add_flags(sandbox_warnings
    -Wall -Wextra -Wpedantic
    -Wshadow -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused
    -Woverloaded-virtual -Wconversion -Wsign-conversion -Wnull-dereference
    -Wdouble-promotion -Wformat -Wformat=2 -Wimplicit-fallthrough
    -Werror=format-security -Wundef
    -Wzero-as-null-pointer-constant)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    _sandbox_add_flags(sandbox_warnings
      -Wmisleading-indentation -Wduplicated-cond -Wduplicated-branches
      -Wlogical-op -Wuseless-cast -Wsuggest-override
      -Wtrampolines -Wbidi-chars=any
      # beyond the cpp-best-practices list:
      -Wcast-align=strict          # plain -Wcast-align is silent on x86; this one is not
      -Wmissing-declarations       # non-static function nobody declared (typo / forgotten static)
      -Wredundant-decls
      -Wformat-signedness -Wformat-overflow=2 -Wformat-truncation=2
      -Walloca -Wdeprecated-copy-dtor)
  elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    _sandbox_add_flags(sandbox_warnings
      -Wmissing-prototypes         # Clang's name for GCC's -Wmissing-declarations
      -Wcomma -Wunreachable-code -Walloca)
  endif()
  if(SANDBOX_WARNINGS_AS_ERRORS)
    target_compile_options(sandbox_warnings INTERFACE -Werror)
  endif()
endif()

# Tutorial code defines plain global functions in one file, without static or a
# header. That is fine there, so switch off the one warning about it. Link this
# AFTER sandbox_warnings: for -W flags the last one wins.
add_library(sandbox_tutorial_code INTERFACE)
if(SANDBOX_IS_GNU_STYLE)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(sandbox_tutorial_code INTERFACE -Wno-missing-declarations)
  else()
    target_compile_options(sandbox_tutorial_code INTERFACE -Wno-missing-prototypes)
  endif()
endif()

# ---------------------------------------------------------------------------
# Sanitizers (instrumented test builds)
# ---------------------------------------------------------------------------
add_library(sandbox_sanitizers INTERFACE)
set(SANDBOX_RUN_ENV "")          # consumed by the run-<ID> targets in CMakeLists.txt

set(_sandbox_sanitizers_on OFF)
if(SANDBOX_ENABLE_ASAN OR SANDBOX_ENABLE_UBSAN OR SANDBOX_ENABLE_LSAN
   OR SANDBOX_ENABLE_TSAN OR SANDBOX_ENABLE_MSAN)
  set(_sandbox_sanitizers_on ON)
endif()

if(SANDBOX_ENABLE_TSAN AND (SANDBOX_ENABLE_ASAN OR SANDBOX_ENABLE_LSAN OR SANDBOX_ENABLE_MSAN))
  message(FATAL_ERROR "ThreadSanitizer cannot be combined with Address/Leak/MemorySanitizer. Use separate presets.")
endif()
if(SANDBOX_ENABLE_MSAN AND (SANDBOX_ENABLE_ASAN OR SANDBOX_ENABLE_LSAN))
  message(FATAL_ERROR "MemorySanitizer cannot be combined with Address/LeakSanitizer. Use separate presets.")
endif()

if(_sandbox_sanitizers_on)
  if(SANDBOX_IS_CL)
    if(SANDBOX_ENABLE_UBSAN OR SANDBOX_ENABLE_LSAN OR SANDBOX_ENABLE_TSAN OR SANDBOX_ENABLE_MSAN)
      message(FATAL_ERROR "cl.exe only supports AddressSanitizer. Use a linux-* preset (WSL) for UBSan/LSan/TSan/MSan.")
    endif()
    target_compile_options(sandbox_sanitizers INTERFACE /fsanitize=address)
    # ASan is incompatible with the run-time checks and incremental linking that
    # CMake enables in Debug by default. (If you ever copy Visual Studio's template
    # CMakeLists, also drop its EditAndContinue /ZI setting: ASan needs /Zi.)
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REGEX REPLACE "/RTC[1csu]+" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
    string(REGEX REPLACE "/INCREMENTAL(:NO)?" "/INCREMENTAL:NO"
           CMAKE_EXE_LINKER_FLAGS_DEBUG "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")

  elseif(SANDBOX_IS_CLANGCL)
    message(FATAL_ERROR "Sanitizers with clang-cl are not configured here. Use the linux-clang-* presets (WSL).")

  else()
    if(SANDBOX_ENABLE_MSAN AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      message(FATAL_ERROR "MemorySanitizer requires Clang.")
    endif()

    set(_kinds "")
    set(_recover_off "")
    if(SANDBOX_ENABLE_ASAN)
      list(APPEND _kinds address)
      # Strict modes. detect_stack_use_after_return is already the default in recent
      # GCC/Clang; it is set explicitly so older toolchains behave the same.
      list(APPEND SANDBOX_RUN_ENV
        "ASAN_OPTIONS=detect_stack_use_after_return=1:strict_string_checks=1:check_initialization_order=1:strict_init_order=1")
    endif()
    if(SANDBOX_ENABLE_UBSAN)
      # float-divide-by-zero and float-cast-overflow are NOT part of "undefined"
      # in either compiler, but both are UB-adjacent bugs worth catching.
      list(APPEND _kinds undefined float-divide-by-zero float-cast-overflow)
      list(APPEND _recover_off undefined float-divide-by-zero float-cast-overflow)
      list(APPEND SANDBOX_RUN_ENV "UBSAN_OPTIONS=print_stacktrace=1")
    endif()
    if(SANDBOX_ENABLE_LSAN)
      list(APPEND _kinds leak)
    endif()
    if(SANDBOX_ENABLE_TSAN)
      list(APPEND _kinds thread)
      list(APPEND SANDBOX_RUN_ENV "TSAN_OPTIONS=second_deadlock_stack=1")
    endif()
    if(SANDBOX_ENABLE_MSAN)
      list(APPEND _kinds memory)
    endif()
    list(JOIN _kinds "," _kinds_csv)
    list(JOIN _recover_off "," _recover_off_csv)

    target_compile_options(sandbox_sanitizers INTERFACE
      -fsanitize=${_kinds_csv} -fno-omit-frame-pointer)
    target_link_options(sandbox_sanitizers INTERFACE -fsanitize=${_kinds_csv})

    if(SANDBOX_ENABLE_UBSAN)
      # Abort on the first finding instead of printing and carrying on.
      target_compile_options(sandbox_sanitizers INTERFACE -fno-sanitize-recover=${_recover_off_csv})
    endif()
    if(SANDBOX_ENABLE_MSAN)
      target_compile_options(sandbox_sanitizers INTERFACE -fsanitize-memory-track-origins)
    endif()
  endif()
endif()

if(SANDBOX_ENABLE_COVERAGE)
  if(SANDBOX_IS_GNU_STYLE)
    target_compile_options(sandbox_sanitizers INTERFACE --coverage)
    target_link_options(sandbox_sanitizers INTERFACE --coverage)
  else()
    message(WARNING "SANDBOX_ENABLE_COVERAGE is only wired up for GCC/Clang.")
  endif()
endif()

# ---------------------------------------------------------------------------
# Checked standard library (opt-in; the sanitizer presets turn it on)
# ---------------------------------------------------------------------------
# ASan alone does NOT see an invalidated iterator that still points into live
# memory (erase() then *it, push_back() within capacity, ...). _GLIBCXX_DEBUG does.
add_library(sandbox_stl_checks INTERFACE)
if(SANDBOX_STL_DEBUG)
  if(SANDBOX_IS_GNU_STYLE)
    target_compile_definitions(sandbox_stl_checks INTERFACE _GLIBCXX_DEBUG)
  else()
    message(STATUS "SANDBOX_STL_DEBUG ignored: MSVC's Debug STL already checks iterators (_ITERATOR_DEBUG_LEVEL=2).")
  endif()
endif()

# ---------------------------------------------------------------------------
# Hardening (see the OpenSSF compiler hardening guide)
# ---------------------------------------------------------------------------
add_library(sandbox_hardening INTERFACE)

if(SANDBOX_ENABLE_HARDENING AND _sandbox_sanitizers_on)
  message(STATUS "Hardening disabled for this configuration: it conflicts with sanitizer builds. Test both ways.")

elseif(SANDBOX_ENABLE_HARDENING)
  if(SANDBOX_IS_CL)
    target_compile_options(sandbox_hardening INTERFACE
      /sdl /GS
      "$<$<NOT:$<CONFIG:Debug>>:/guard:cf>")      # CFG is incompatible with incremental linking
    target_link_options(sandbox_hardening INTERFACE
      /DYNAMICBASE /NXCOMPAT
      "$<$<NOT:$<CONFIG:Debug>>:/GUARD:CF>")
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
      target_link_options(sandbox_hardening INTERFACE /HIGHENTROPYVA)   # 64-bit images only (LNK1246 on x86)
    endif()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "AMD64|x86_64|X86|x86")
      target_link_options(sandbox_hardening INTERFACE /CETCOMPAT)   # shadow stack
    endif()
    if(SANDBOX_MSVC_SPECTRE)
      target_compile_options(sandbox_hardening INTERFACE /Qspectre)
    endif()
    # MSVC STL hardening (VS 2022 17.14 / VS 2026): bounds checks etc. in Release.
    # (Debug already has _ITERATOR_DEBUG_LEVEL=2.) Not verified on this machine.
    target_compile_definitions(sandbox_hardening INTERFACE
      "$<$<NOT:$<CONFIG:Debug>>:_MSVC_STL_HARDENING=1>")

  elseif(SANDBOX_IS_GNU_STYLE)
    set(CMAKE_POSITION_INDEPENDENT_CODE ON)        # -fPIE / -pie for executables (ASLR)

    # Protections that detect or contain bugs without changing what the program means.
    _sandbox_add_flags(sandbox_hardening
      -fstack-protector-strong -fstack-clash-protection
      -fcf-protection=full                          # x86-64 only
      -mbranch-protection=standard                  # AArch64 only
      -fzero-call-used-regs=used-gpr
      -fstrict-flex-arrays=3)

    if(SANDBOX_MASK_UB)
      # "Production code" group: keep defined behaviour where the standard has none.
      # These HIDE bugs (uninitialised reads become 0, signed overflow wraps) and
      # -fno-delete-null-pointer-checks switches off GCC's -Wnull-dereference, which
      # then also hides -Wuse-after-free in optimised builds. Opt-in only.
      _sandbox_add_flags(sandbox_hardening
        -fno-delete-null-pointer-checks -fno-strict-overflow -fno-strict-aliasing
        -ftrivial-auto-var-init=zero
        -fzero-init-padding-bits=all)               # GCC 15+
    endif()

    # Checked standard library. _GLIBCXX_DEBUG is a separate opt-in (SANDBOX_STL_DEBUG)
    # because it changes the ABI of std containers. _GLIBCXX_ASSERTIONS is ABI-safe.
    target_compile_definitions(sandbox_hardening INTERFACE _GLIBCXX_ASSERTIONS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      # Only libc++ reads this one; libstdc++ ignores it.
      target_compile_definitions(sandbox_hardening INTERFACE
        "$<IF:$<CONFIG:Debug>,_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG,_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST>")
    endif()

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
      # _FORTIFY_SOURCE only does anything with optimization on, hence not in Debug.
      target_compile_options(sandbox_hardening INTERFACE
        "$<$<NOT:$<CONFIG:Debug>>:-U_FORTIFY_SOURCE>"
        "$<$<NOT:$<CONFIG:Debug>>:-D_FORTIFY_SOURCE=3>")
      target_link_options(sandbox_hardening INTERFACE
        -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -Wl,--as-needed)
    endif()
  endif()
endif()

# ---------------------------------------------------------------------------
# Static analysis (set globally: applies to every target created afterwards)
# ---------------------------------------------------------------------------
if(SANDBOX_ENABLE_CLANG_TIDY)
  find_program(SANDBOX_CLANG_TIDY_EXE NAMES clang-tidy)
  if(NOT SANDBOX_CLANG_TIDY_EXE)
    message(FATAL_ERROR "SANDBOX_ENABLE_CLANG_TIDY is ON but clang-tidy was not found.")
  endif()
  set(CMAKE_CXX_CLANG_TIDY "${SANDBOX_CLANG_TIDY_EXE}")
  if(SANDBOX_IS_CL)
    # clang-tidy parses cl.exe's command line in clang-cl mode: it needs /EHsc and
    # should ignore cl-only /wNNNN switches it does not know.
    list(APPEND CMAKE_CXX_CLANG_TIDY --extra-arg=/EHsc --extra-arg=-Wno-unknown-argument)
  endif()
  # Checks and WarningsAsErrors come from .clang-tidy at the repo root.
endif()

if(SANDBOX_ENABLE_CPPCHECK)
  find_program(SANDBOX_CPPCHECK_EXE NAMES cppcheck)
  if(NOT SANDBOX_CPPCHECK_EXE)
    message(FATAL_ERROR "SANDBOX_ENABLE_CPPCHECK is ON but cppcheck was not found.")
  endif()
  set(CMAKE_CXX_CPPCHECK
    "${SANDBOX_CPPCHECK_EXE}"
    --enable=warning,style,performance,portability
    --inline-suppr
    --suppress=missingIncludeSystem
    --error-exitcode=2
    --std=c++${CMAKE_CXX_STANDARD})
endif()

# ---------------------------------------------------------------------------
# Helpers used by the root CMakeLists.txt
# ---------------------------------------------------------------------------
function(sandbox_apply_options target)
  target_link_libraries(${target} PRIVATE
    sandbox_warnings sandbox_hardening sandbox_stl_checks sandbox_sanitizers)
endfunction()

# libFuzzer entry point: the exercise defines
#   extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
# and must NOT define main(). Hardening is not applied: _FORTIFY_SOURCE and the
# overflow/aliasing flags conflict with the sanitizers fuzzing relies on.
function(sandbox_make_fuzzer target)
  target_link_libraries(${target} PRIVATE sandbox_warnings)
  target_compile_options(${target} PRIVATE
    -fsanitize=fuzzer,address,undefined
    -fno-sanitize-recover=undefined
    -fno-omit-frame-pointer)
  target_link_options(${target} PRIVATE -fsanitize=fuzzer,address,undefined)
endfunction()

# ---------------------------------------------------------------------------
# Report flags this compiler did not accept (otherwise they vanish silently)
# ---------------------------------------------------------------------------
get_property(_sandbox_skipped GLOBAL PROPERTY SANDBOX_SKIPPED_FLAGS)
if(_sandbox_skipped)
  list(JOIN _sandbox_skipped " " _sandbox_skipped_str)
  message(STATUS "Flags not supported by ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} (skipped): ${_sandbox_skipped_str}")
endif()
get_property(_sandbox_skipped_c GLOBAL PROPERTY SANDBOX_SKIPPED_C_FLAGS)
if(_sandbox_skipped_c)
  list(JOIN _sandbox_skipped_c " " _sandbox_skipped_c_str)
  message(STATUS "Flags not used for C files (C++-only, or not supported by ${CMAKE_C_COMPILER_ID} ${CMAKE_C_COMPILER_VERSION}): ${_sandbox_skipped_c_str}")
endif()
if(NOT CMAKE_C_COMPILER_ID STREQUAL CMAKE_CXX_COMPILER_ID)
  message(WARNING "C compiler (${CMAKE_C_COMPILER_ID}) differs from the C++ compiler (${CMAKE_CXX_COMPILER_ID}). "
                  "Set CMAKE_C_COMPILER in the preset to match, or the C exercises get the wrong flags.")
endif()

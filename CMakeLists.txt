cmake_minimum_required(VERSION 3.20)

project(Irodori VERSION 0.3.0 LANGUAGES C)

include(GNUInstallDirs)

# Tests and examples default to ON only when Irodori is the top-level project.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(IRODORI_IS_TOP_LEVEL ON)
else()
  set(IRODORI_IS_TOP_LEVEL OFF)
endif()

option(IRODORI_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(IRODORI_BUILD_TESTS "Build the Irodori unit tests" ${IRODORI_IS_TOP_LEVEL})
option(IRODORI_BUILD_EXAMPLES "Build the Irodori examples" ${IRODORI_IS_TOP_LEVEL})

# C17 where CMake knows it (3.21+); CMake 3.20 only knows up to C11.
if(CMAKE_VERSION VERSION_LESS 3.21)
  set(IRODORI_C_STANDARD 11)
else()
  set(IRODORI_C_STANDARD 17)
endif()

# Compiler warnings, applied per target (never leaked to consumers).
function(irodori_set_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
    if(IRODORI_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE /WX)
    endif()
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    if(IRODORI_WARNINGS_AS_ERRORS)
      target_compile_options(${target} PRIVATE -Werror)
    endif()
  endif()
endfunction()

function(irodori_set_standard target)
  set_target_properties(${target} PROPERTIES
    C_STANDARD ${IRODORI_C_STANDARD}
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
endfunction()

# ---------------------------------------------------------------------------
# Library (static, no dependencies)
# ---------------------------------------------------------------------------
add_library(irodori STATIC
  src/irodori_style.c
  src/irodori_text.c
  src/irodori_width.c
  src/irodori_truncate.c
  src/irodori_join.c
  src/irodori_degrade.c
  src/irodori_render.c)
add_library(Irodori::irodori ALIAS irodori)

target_include_directories(irodori
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
irodori_set_standard(irodori)
irodori_set_warnings(irodori)

# ---------------------------------------------------------------------------
# Tests (all labelled `unit`; no terminal, no network)
# ---------------------------------------------------------------------------
if(IRODORI_BUILD_TESTS)
  enable_testing()

  foreach(test_name
    width_cases golden_ansi style_cases
    truncate_cases pad_cases degrade_cases truncate_property
    block_cases join_cases stack_cases join_property join_golden)
    add_executable(${test_name} tests/${test_name}.c)
    target_link_libraries(${test_name} PRIVATE irodori)
    irodori_set_standard(${test_name})
    irodori_set_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES LABELS unit)
  endforeach()

  # Keep the version macros in include/irodori/irodori.h in sync with project().
  target_compile_definitions(style_cases PRIVATE
    IRODORI_EXPECTED_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    IRODORI_EXPECTED_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    IRODORI_EXPECTED_VERSION_PATCH=${PROJECT_VERSION_PATCH})
endif()

# ---------------------------------------------------------------------------
# Examples (manual demo; not a CTest test)
# ---------------------------------------------------------------------------
if(IRODORI_BUILD_EXAMPLES)
  add_executable(styled_menu examples/styled_menu.c)
  target_link_libraries(styled_menu PRIVATE irodori)
  irodori_set_standard(styled_menu)
  irodori_set_warnings(styled_menu)
endif()

# ---------------------------------------------------------------------------
# Install: static library + public headers (+ exported targets)
# ---------------------------------------------------------------------------
install(TARGETS irodori
  EXPORT IrodoriTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT IrodoriTargets
  NAMESPACE Irodori::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Irodori)

# SPDX-License-Identifier: MIT

# Native PC benchmarks. Run ./scripts/fetch.sh first; ./scripts/run_all.sh
# configures, builds and runs everything. One executable per implementation,
# because each Trice profile needs its own triceConfig.h.
cmake_minimum_required(VERSION 3.16)
project(logger_benchmarks_native C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# Benchmarks are meaningless without optimization; default to Release.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(COMMON "${ROOT}/common")
set(TRICE_SRC "${ROOT}/third_party/trice/src")
set(NANOPRINTF "${ROOT}/third_party/nanoprintf")
set(TRICE_TOOL "${ROOT}/third_party/trice-tool/trice${CMAKE_EXECUTABLE_SUFFIX}")
set(GENERATED "${CMAKE_BINARY_DIR}/generated")

foreach(required "${TRICE_SRC}/trice.h" "${NANOPRINTF}/nanoprintf.h" "${TRICE_TOOL}")
  if(NOT EXISTS "${required}")
    message(FATAL_ERROR "Missing ${required}. Run ./scripts/fetch.sh first.")
  endif()
endforeach()

# 'trice bind' writes the ID sidecar headers for cases_trice.c into the build
# folder and keeps til.json and li.json (repository root) up to date. The
# source already carries its sidecar include, so bind does not change it.
set(BIND_STAMP "${CMAKE_BINARY_DIR}/trice_bind.stamp")
add_custom_command(
  OUTPUT "${BIND_STAMP}"
  COMMAND "${TRICE_TOOL}" bind
          -src "${COMMON}/cases_trice.c"
          -genDir "${GENERATED}"
          -til "${ROOT}/til.json"
          -li "${ROOT}/li.json"
          -liRoot "${ROOT}"
          -IDMin 1000 -IDMax 1999
  COMMAND "${CMAKE_COMMAND}" -E touch "${BIND_STAMP}"
  DEPENDS "${COMMON}/cases_trice.c"
  WORKING_DIRECTORY "${ROOT}"
  COMMENT "Assigning Trice IDs with trice bind"
  VERBATIM)
add_custom_target(trice_bind DEPENDS "${BIND_STAMP}")

file(GLOB TRICE_LIBRARY_SOURCES "${TRICE_SRC}/*.c")

# add_trice_bench builds one Trice profile from native/<profile>/triceConfig.h.
# Include order: generated and profile headers first, library defaults last.
function(add_trice_bench profile)
  set(target "bench_${profile}")
  string(REPLACE "-" "_" target "${target}")
  add_executable(${target} "${COMMON}/bench.c" "${COMMON}/cases_trice.c" ${TRICE_LIBRARY_SOURCES})
  target_include_directories(${target} PRIVATE
    "${GENERATED}" "${CMAKE_CURRENT_SOURCE_DIR}/${profile}" "${COMMON}"
    "${TRICE_SRC}" "${TRICE_SRC}/default_conf")
  target_compile_definitions(${target} PRIVATE BENCH_IMPL_NAME="${profile}")
  add_dependencies(${target} trice_bind)
endfunction()

# add_printf_bench builds one printf-style implementation.
function(add_printf_bench name use_nanoprintf)
  set(target "bench_${name}")
  add_executable(${target} "${COMMON}/bench.c" "${COMMON}/cases_printf.c")
  target_include_directories(${target} PRIVATE "${COMMON}" "${NANOPRINTF}")
  target_compile_definitions(${target} PRIVATE BENCH_IMPL_NAME="${name}" BENCH_NANOPRINTF=${use_nanoprintf})
endfunction()

add_trice_bench(trice-fast)
add_trice_bench(trice-typical)
add_printf_bench(snprintf 0)
add_printf_bench(nanoprintf 1)

cmake_minimum_required(VERSION 3.16)
project(otawa-ilp-plugins LANGUAGES CXX)

find_program(OTAWA_CONFIG NAMES otawa-config)
if(NOT OTAWA_CONFIG)
  message(FATAL_ERROR "Set OTAWA_CONFIG to the path to otawa-config.")
endif()

execute_process(
  COMMAND "${OTAWA_CONFIG}" --cmake
  OUTPUT_VARIABLE OTAWA_CMAKE
  OUTPUT_STRIP_TRAILING_WHITESPACE
  RESULT_VARIABLE OTAWA_CONFIG_RESULT
)
if(NOT OTAWA_CONFIG_RESULT STREQUAL "0" OR NOT EXISTS "${OTAWA_CMAKE}")
  message(FATAL_ERROR "Cannot find Otawa.cmake through ${OTAWA_CONFIG}.")
endif()
include("${OTAWA_CMAKE}")

foreach(solver IN ITEMS scip fscip highs)
  OTAWA_PLUGIN("${solver}" "ilp" "${solver}.cpp")
  target_compile_options("${solver}" PRIVATE -Wall)
endforeach()

# Prints the file that the last argument names and ends with an error: short-output.cmake's program that fails.
math(EXPR last "${CMAKE_ARGC} - 1")
execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${CMAKE_ARGV${last}}")
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.29)
  cmake_language(EXIT 8)
endif()
message(FATAL_ERROR "exit status 8")

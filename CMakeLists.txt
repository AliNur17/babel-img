cmake_minimum_required(VERSION 3.16)
project(babel C)

if(NOT WIN32)
  message(FATAL_ERROR "babel runs only on Windows.")
endif()

add_executable(babel src/babel.c)
target_compile_definitions(babel PRIVATE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)

if(MSVC)
  target_compile_options(babel PRIVATE /W4)
else()
  # MinGW: wmain is the entry point.
  target_compile_options(babel PRIVATE -Wall -Wextra)
  target_link_options(babel PRIVATE -municode)
endif()

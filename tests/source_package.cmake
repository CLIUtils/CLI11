# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.14)
include("${source_config}")

# Use fixed paths so the build directory itself cannot match an exclusion.
set(files /src/notes.swp /src/notesaswp /src/notes.swp.txt)
foreach(pattern IN LISTS CPACK_IGNORE_FILES)
  list(FILTER files EXCLUDE REGEX "${pattern}")
endforeach()

if(NOT files STREQUAL "/src/notesaswp;/src/notes.swp.txt")
  message(FATAL_ERROR "Unexpected source package contents: ${files}")
endif()

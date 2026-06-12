# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "")
  file(REMOVE_RECURSE
  "CMakeFiles/tempus_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/tempus_autogen.dir/ParseCache.txt"
  "tempus_autogen"
  )
endif()

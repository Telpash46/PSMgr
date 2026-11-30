# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  [[CMakeFiles\PassVault_autogen.dir\AutogenUsed.txt]]
  [[CMakeFiles\PassVault_autogen.dir\ParseCache.txt]]
  "PassVault_autogen"
  )
endif()

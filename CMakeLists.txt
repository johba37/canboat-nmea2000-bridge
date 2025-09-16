cmake_minimum_required(VERSION 3.18)
project(canboat_nmea2000_bridge VERSION 0.1.0 LANGUAGES CXX)

option(CANBOAT_N2K_BUILD_EXAMPLE "Build the analyzer JSON bridge example" ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if (CANBOAT_N2K_BUILD_EXAMPLE)
  if (NOT DEFINED NMEA2000_SOURCE_DIR)
    set(NMEA2000_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../NMEA2000" CACHE PATH "Path to the NMEA2000 source tree")
  endif()

  if (EXISTS "${NMEA2000_SOURCE_DIR}/CMakeLists.txt")
    add_subdirectory(${NMEA2000_SOURCE_DIR} NMEA2000_build EXCLUDE_FROM_ALL)
  else()
    message(FATAL_ERROR "Set NMEA2000_SOURCE_DIR to a checkout of the ttlappalainen/NMEA2000 library")
  endif()

  add_library(canboat_json_bridge STATIC
    src/AnalyzerJsonParser.cpp
  )
  target_include_directories(canboat_json_bridge
    PUBLIC
      ${CMAKE_CURRENT_SOURCE_DIR}/include
      ${NMEA2000_SOURCE_DIR}/src
  )
  target_compile_features(canboat_json_bridge PUBLIC cxx_std_17)

  add_executable(cz_bridge
    src/bridge_main.cpp
  )
  target_link_libraries(cz_bridge
    PRIVATE
      canboat_json_bridge
      nmea2000
  )
endif()

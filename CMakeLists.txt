cmake_minimum_required(VERSION 3.16)
project(FirmwareNetworkingFeature LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# Output dirs (helpful on Windows multi-config)
if(NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
if(NOT CMAKE_LIBRARY_OUTPUT_DIRECTORY)
  set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
if(NOT CMAKE_ARCHIVE_OUTPUT_DIRECTORY)
  set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/hw)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/fw)

add_library(simnic
  hw/sim_nic.cpp
)

add_library(firmware
  fw/firmware.cpp
)
target_link_libraries(firmware PRIVATE simnic)

add_executable(host_app
  sw/host_app.cpp
)
target_link_libraries(host_app PRIVATE firmware simnic)



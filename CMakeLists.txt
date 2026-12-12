cmake_minimum_required(VERSION 3.20)
project(EQ2Emu LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(EQ2EMU_ENABLE_DISCORD "Build WorldServer with the Discord chat bridge" OFF)
option(EQ2EMU_NATIVE_ARCH "Optimize for the build machine's CPU" ON)
set(EQ2EMU_FMT_SOURCE_DIR "" CACHE PATH "Optional path to a fmt source checkout")
set(EQ2EMU_RECAST_SOURCE_DIR "" CACHE PATH "Optional path to a Recast Navigation source checkout")

include(cmake/Dependencies.cmake)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_subdirectory(source/common)
add_subdirectory(source/LoginServer)
add_subdirectory(source/WorldServer)

install(TARGETS Login WorldServer RUNTIME DESTINATION .)

option(BUILD_TESTING "Build the offline EQ2Emu tests" OFF)
if(BUILD_TESTING)
    include(CTest)
    add_subdirectory(tests)
endif()

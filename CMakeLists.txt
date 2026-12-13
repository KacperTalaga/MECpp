cmake_minimum_required(VERSION 3.21)

project(eurosim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EUROSIM_BUILD_TESTS "Build the EuroSim test suites" ON)
option(EUROSIM_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Warnings)
include(Dependencies)

# Modules are added only if their directory exists, so nobody has to edit this file.
foreach(module IN ITEMS core io model tournament montecarlo report)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/${module}/CMakeLists.txt")
        add_subdirectory(src/${module})
    endif()
endforeach()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/app/CMakeLists.txt")
    add_subdirectory(app)
endif()

if(EUROSIM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

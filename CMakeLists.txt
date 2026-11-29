cmake_minimum_required(VERSION 3.26)
project(ruz-spbstu-tracker LANGUAGES CXX VERSION 0.1)

option(ENABLE_TESTS "Enable building tests" ON)

include(cmake/dependencies.cmake)
include(cmake/project_options.cmake)

add_subdirectory(src/common)
add_subdirectory(src/server)
add_subdirectory(src/client)

if(ENABLE_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()


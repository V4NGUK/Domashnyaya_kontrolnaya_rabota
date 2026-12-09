cmake_minimum_required(VERSION 3.20)
project(config8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(cmake/dependencies.cmake)

add_library(config8_core src/converter.cpp src/cli.cpp)
target_include_directories(config8_core PUBLIC src)
target_include_directories(config8_core SYSTEM PRIVATE "${DEPENDENCY_DIR}")
add_executable(config8 src/main.cpp)
target_link_libraries(config8 PRIVATE config8_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(config8_tests tests/test_main.cpp)
    target_link_libraries(config8_tests PRIVATE config8_core)
    target_include_directories(config8_tests SYSTEM PRIVATE "${DEPENDENCY_DIR}")
    add_test(NAME unit COMMAND config8_tests)
    add_test(NAME cli COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:config8>"
        "-DPROJECT=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/cli-tests/$<CONFIG>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.cmake")
    set_tests_properties(unit cli PROPERTIES TIMEOUT 60)
endif()

foreach(target config8_core config8 config8_tests)
    if(TARGET ${target})
        if(MSVC)
            target_compile_options(${target} PRIVATE /W4 /WX /utf-8 /permissive- /Zc:__cplusplus)
        else()
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
        endif()
    endif()
endforeach()

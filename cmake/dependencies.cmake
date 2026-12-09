set(DEPENDENCY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/.deps" CACHE PATH "Dependency headers")
file(MAKE_DIRECTORY "${DEPENDENCY_DIR}")

function(fetch_header name url hash)
    set(destination "${DEPENDENCY_DIR}/${name}")
    if(EXISTS "${destination}")
        file(SHA256 "${destination}" actual)
        if(actual STREQUAL hash)
            return()
        endif()
        message(FATAL_ERROR "Invalid SHA256: ${destination}. Remove this file and configure again.")
    endif()
    file(DOWNLOAD "${url}" "${destination}.tmp" STATUS result TLS_VERIFY ON TIMEOUT 90)
    list(GET result 0 code)
    if(NOT code EQUAL 0)
        file(REMOVE "${destination}.tmp")
        message(FATAL_ERROR "Cannot download ${name}: ${result}")
    endif()
    file(SHA256 "${destination}.tmp" actual)
    if(NOT actual STREQUAL hash)
        file(REMOVE "${destination}.tmp")
        message(FATAL_ERROR "Invalid downloaded SHA256: ${name}")
    endif()
    file(RENAME "${destination}.tmp" "${destination}")
endfunction()

fetch_header(peglib.h
    "https://raw.githubusercontent.com/yhirose/cpp-peglib/v1.19.1/peglib.h"
    "a5f8863d5770a32e01a71274e4d3481c76b241db3e90683eff3b2bdbff52d39d")
fetch_header(json.hpp
    "https://raw.githubusercontent.com/nlohmann/json/v3.12.0/single_include/nlohmann/json.hpp"
    "aaf127c04cb31c406e5b04a63f1ae89369fccde6d8fa7cdda1ed4f32dfc5de63")

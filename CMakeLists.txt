cmake_minimum_required(VERSION 3.20)
project(live_sermon_translation LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LST_BUILD_TESTS "Build unit tests" ON)

add_library(lst_core
    src/app.cpp
    src/config.cpp
    src/glossary.cpp
    src/http_server.cpp
    src/json.cpp
    src/session.cpp
    src/translation.cpp
    src/transcription.cpp
    src/web_assets.cpp
)

target_include_directories(lst_core PUBLIC src)

if(WIN32)
    target_link_libraries(lst_core PUBLIC ws2_32)
endif()

add_executable(lst
    src/main.cpp
)

target_link_libraries(lst PRIVATE lst_core)

if(LST_BUILD_TESTS)
    enable_testing()

    add_executable(lst_tests
        tests/test_main.cpp
    )

    target_link_libraries(lst_tests PRIVATE lst_core)
    add_test(NAME lst_tests COMMAND lst_tests)
endif()

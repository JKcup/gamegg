cmake_minimum_required(VERSION 3.20)

project(DomCore
    VERSION 0.1.0
    DESCRIPTION "The foundational runtime core for the GamEgg engine"
    LANGUAGES CXX
)

option(DOMCORE_BUILD_EXAMPLE "Build the DomCore example" ON)

find_package(Threads REQUIRED)

add_library(domcore
    src/dom_core.cpp
    src/thread_controller.cpp
)

add_library(DomCore::DomCore ALIAS domcore)

target_include_directories(domcore
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(domcore PUBLIC cxx_std_17)
target_link_libraries(domcore PUBLIC Threads::Threads)

if(MSVC)
    target_compile_options(domcore PRIVATE /W4 /permissive-)
else()
    target_compile_options(domcore PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(DOMCORE_BUILD_EXAMPLE)
    add_executable(domcore_example
        examples/main.cpp
    )
    target_link_libraries(domcore_example PRIVATE DomCore::DomCore)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(domcore_tests
        tests/domcore_tests.cpp
    )
    target_link_libraries(domcore_tests PRIVATE DomCore::DomCore)
    add_test(NAME domcore_tests COMMAND domcore_tests)

    add_executable(subcore_tests
        tests/subcore_tests.cpp
    )
    target_link_libraries(subcore_tests PRIVATE DomCore::DomCore)
    add_test(NAME subcore_tests COMMAND subcore_tests)
endif()
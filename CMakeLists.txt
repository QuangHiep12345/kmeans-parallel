cmake_minimum_required(VERSION 3.16)
project(kmeans_parallel VERSION 1.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "CMAKE_BUILD_TYPE not set, defaulting to Release")
    set(CMAKE_BUILD_TYPE Release CACHE STRING
        "Choose the type of build (Debug, Release, RelWithDebInfo, MinSizeRel)" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)

add_library(kmeans_options INTERFACE)
target_compile_features(kmeans_options INTERFACE cxx_std_17)
target_link_libraries(kmeans_options INTERFACE OpenMP::OpenMP_CXX)

if(MSVC)
    target_compile_options(kmeans_options INTERFACE
        /W4
        $<$<CONFIG:Release>:/O2>
    )
else()
    target_compile_options(kmeans_options INTERFACE
        -Wall -Wextra
        $<$<CONFIG:Release>:-O3>
    )
endif()

option(BUILD_KMEANS_APP "Build kmeans CLI executable" ON)
option(BUILD_DOT_BENCH  "Build dot_bench executable"  ON)
include(CTest) 

set(KMEANS_CORE_ALL_FILES
    src/data_gen.cpp
    src/io.cpp
    src/init.cpp
    src/kmeans_seq.cpp
    src/kmeans_omp.cpp
)

set(KMEANS_CORE_SOURCES "")
foreach(_src IN LISTS KMEANS_CORE_ALL_FILES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_src}")
        list(APPEND KMEANS_CORE_SOURCES "${_src}")
    else()
        message(STATUS "[kmeans_core] Missing ${_src} -> skipped for now")
    endif()
endforeach()

if(KMEANS_CORE_SOURCES)
    add_library(kmeans_core STATIC ${KMEANS_CORE_SOURCES})
    target_include_directories(kmeans_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(kmeans_core PUBLIC kmeans_options)
else()
    add_library(kmeans_core INTERFACE)
    target_include_directories(kmeans_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(kmeans_core INTERFACE kmeans_options)
    message(STATUS "[kmeans_core] No core .cpp files found yet -> using temporary INTERFACE target")
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/dot_product.cpp")
    add_library(dot_core STATIC src/dot_product.cpp)
    target_include_directories(dot_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(dot_core PUBLIC kmeans_options)
else()
    message(STATUS "[dot_core] Missing src/dot_product.cpp -> skipped for now")
endif()

function(add_optional_executable TARGET_NAME)
    set(options IS_TEST)
    set(oneValueArgs "")
    set(multiValueArgs SOURCES REQUIRED_FILES LIBS)
    cmake_parse_arguments(ARG "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    set(_missing "")
    foreach(_f IN LISTS ARG_SOURCES ARG_REQUIRED_FILES)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_f}")
            list(APPEND _missing "${_f}")
        endif()
    endforeach()

    if(_missing)
        list(REMOVE_DUPLICATES _missing)
        string(JOIN ", " _missing_str ${_missing})
        message(STATUS "[skip] Target '${TARGET_NAME}' disabled (missing: ${_missing_str})")
        return()
    endif()

    add_executable(${TARGET_NAME} ${ARG_SOURCES})
    target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    if(ARG_LIBS)
        target_link_libraries(${TARGET_NAME} PRIVATE ${ARG_LIBS})
    endif()

    if(ARG_IS_TEST)
        add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
    endif()
endfunction()

if(BUILD_KMEANS_APP)
    # Target chan doan rieng, khong lien ket kmeans_core va khong ghi CSV.
    add_executable(kmeans_stub EXCLUDE_FROM_ALL
        src/main.cpp src/kmeans_stub.cpp src/data_gen.cpp src/io.cpp
        src/init.cpp src/kmeans_omp.cpp)
    target_include_directories(kmeans_stub PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(kmeans_stub PRIVATE kmeans_options)
    target_compile_definitions(kmeans_stub PRIVATE KMEANS_STUB_BUILD=1)
    if(WIN32)
        target_link_libraries(kmeans_stub PRIVATE shell32)
    endif()

    add_optional_executable(kmeans
        SOURCES        src/main.cpp
        REQUIRED_FILES ${KMEANS_CORE_ALL_FILES}
        LIBS           kmeans_core
    )
    if(WIN32 AND TARGET kmeans)
        target_link_libraries(kmeans PRIVATE shell32)
    endif()
endif()

if(BUILD_DOT_BENCH)
    add_optional_executable(dot_bench
        SOURCES        src/dot_bench.cpp
        REQUIRED_FILES src/dot_product.cpp
        LIBS           dot_core
    )
endif()

if(BUILD_TESTING)
    add_optional_executable(test_timer
        SOURCES tests/test_timer.cpp
        LIBS    kmeans_options
        IS_TEST
    )

    add_optional_executable(test_seq
        SOURCES        tests/test_seq.cpp
        REQUIRED_FILES src/kmeans_seq.cpp
        LIBS           kmeans_core
        IS_TEST
    )

    add_optional_executable(test_omp_vs_seq
        SOURCES        tests/test_omp_vs_seq.cpp
        REQUIRED_FILES src/kmeans_seq.cpp src/kmeans_omp.cpp
        LIBS           kmeans_core
        IS_TEST
    )

    add_optional_executable(test_dot
        SOURCES        tests/test_dot.cpp
        REQUIRED_FILES src/dot_product.cpp
        LIBS           dot_core
        IS_TEST
    )
endif()

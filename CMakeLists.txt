cmake_minimum_required(VERSION 3.10)
project(V8Prebuilt LANGUAGES NONE)

set(V8_VERSION_TAG "v8_12.9.202.28_r14_vs2022")
set(ARCHIVE_FILENAME "${V8_VERSION_TAG}.zip")
set(ARCHIVE_URL "https://github.com/ialex32x/GodotJS-Dependencies/releases/download/${V8_VERSION_TAG}/${ARCHIVE_FILENAME}")

if(WIN32)
    set(PLATFORM_NAME "windows")
    set(SEP "_")
elseif(APPLE)
    set(PLATFORM_NAME "macos")
    set(SEP ".")
else()
    set(PLATFORM_NAME "linux")
    set(SEP ".")
endif()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^[Aa][Rr][Mm]64$")
    set(ARCH_NAME "arm64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^[Xx]86_64$")
    set(ARCH_NAME "x86_64")
else()
    message(FATAL_ERROR "Unsupported architecture: ${CMAKE_SYSTEM_PROCESSOR}")
endif()

set(BIN_DIR_NAME "${PLATFORM_NAME}${SEP}${ARCH_NAME}${SEP}release")

set(DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/_deps/v8prebuilt")
set(ARCHIVE_PATH "${DOWNLOAD_DIR}/${ARCHIVE_FILENAME}")
set(EXTRACT_DIR "${DOWNLOAD_DIR}/src")

file(MAKE_DIRECTORY "${DOWNLOAD_DIR}")

if(NOT EXISTS "${ARCHIVE_PATH}")
    message(STATUS "Downloading V8 prebuilt archive from ${ARCHIVE_URL}")
    file(DOWNLOAD
        "${ARCHIVE_URL}"
        "${ARCHIVE_PATH}"
        SHOW_PROGRESS
        STATUS DOWNLOAD_STATUS
    )
    list(GET DOWNLOAD_STATUS 0 STATUS_CODE)
    if(NOT STATUS_CODE EQUAL 0)
        message(FATAL_ERROR "Failed to download archive: ${DOWNLOAD_STATUS}")
    endif()
endif()

if(NOT EXISTS "${EXTRACT_DIR}")
    message(STATUS "Extracting archive to ${EXTRACT_DIR}")
    file(MAKE_DIRECTORY "${EXTRACT_DIR}")
    file(ARCHIVE_EXTRACT INPUT "${ARCHIVE_PATH}" DESTINATION "${EXTRACT_DIR}")
endif()

if(NOT EXISTS "${EXTRACT_DIR}/v8/include")
    message(FATAL_ERROR "Missing include directory in V8 archive")
endif()

if(NOT EXISTS "${EXTRACT_DIR}/v8/${BIN_DIR_NAME}")
    message(FATAL_ERROR "Missing binary directory: ${BIN_DIR_NAME}")
endif()

add_library(v8 INTERFACE)

target_compile_features(v8 INTERFACE cxx_std_20)

target_include_directories(v8 INTERFACE
    "${EXTRACT_DIR}/v8/include"
)

target_link_directories(v8 INTERFACE
    "${EXTRACT_DIR}/v8/${BIN_DIR_NAME}"
)

if(WIN32)
    set(V8_LIB_FILE "${EXTRACT_DIR}/v8/${BIN_DIR_NAME}/v8_monolith.lib")
elseif(APPLE)
    set(V8_LIB_FILE "${EXTRACT_DIR}/v8/${BIN_DIR_NAME}/libv8_monolith.a")
else()
    set(V8_LIB_FILE "${EXTRACT_DIR}/v8/${BIN_DIR_NAME}/libv8_monolith.a")
endif()

if(EXISTS "${V8_LIB_FILE}")
    target_link_libraries(v8 INTERFACE "${V8_LIB_FILE}")
else()
    message(WARNING "Expected V8 library file not found: ${V8_LIB_FILE}")
endif()

option(V8PREBUILT_ENABLE_TEST "Build test binary for V8" OFF)

if(V8PREBUILT_ENABLE_TEST)
    enable_language(CXX)

    add_executable(v8_test
        test/main.cpp
    )

    target_link_libraries(v8_test PRIVATE v8)

    target_compile_features(v8_test PRIVATE cxx_std_23)
    target_compile_definitions(v8_test PRIVATE
        V8_COMPRESS_POINTERS=1
    )
endif()

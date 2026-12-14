cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

set(GEODE_TARGET_PLATFORM "Win64")

project(JobDestroyer9000 VERSION 1.0.0)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})

CPMAddPackage(
    NAME curl
    GITHUB_REPOSITORY curl/curl
    GIT_TAG curl-8_11_1
    OPTIONS
        "BUILD_CURL_EXE OFF"
        "BUILD_SHARED_LIBS OFF"
        "BUILD_STATIC_LIBS ON"
        "BUILD_TESTING OFF"
        "CURL_USE_SCHANNEL ON"
        "CURL_USE_OPENSSL OFF"
        "CURL_USE_LIBPSL OFF"
        "USE_LIBIDN2 OFF"
        "USE_WIN32_LDAP OFF"
        "CURL_DISABLE_LDAP ON"
        "CURL_ZLIB OFF"
        "CURL_BROTLI OFF"
        "CURL_ZSTD OFF"
        "HAVE__STRDUP ON"
)

target_compile_definitions(${PROJECT_NAME} PRIVATE CURL_STATICLIB)
target_link_libraries(${PROJECT_NAME} libcurl)
target_link_libraries(${PROJECT_NAME} oldnames)

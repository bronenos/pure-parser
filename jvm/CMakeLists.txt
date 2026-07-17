cmake_minimum_required(VERSION 3.22)

project(pure_parser_jni CXX)

set(REPO_ROOT ${CMAKE_CURRENT_LIST_DIR}/..)

if(NOT DEFINED ENV{JAVA_HOME} AND DEFINED CMAKE_JAVA_HOME)
    set(ENV{JAVA_HOME} "${CMAKE_JAVA_HOME}")
endif()

if(NOT DEFINED ENV{JAVA_HOME})
    message(FATAL_ERROR "JAVA_HOME is not set")
endif()

set(JNI_INCLUDE_DIRS "$ENV{JAVA_HOME}/include")
if(APPLE)
    list(APPEND JNI_INCLUDE_DIRS "$ENV{JAVA_HOME}/include/darwin")
elseif(UNIX)
    list(APPEND JNI_INCLUDE_DIRS "$ENV{JAVA_HOME}/include/linux")
elseif(WIN32)
    list(APPEND JNI_INCLUDE_DIRS "$ENV{JAVA_HOME}/include/win32")
endif()

add_library(
    pure_parser
    SHARED
    ${REPO_ROOT}/cpp_src/PureScanner.cpp
    ${REPO_ROOT}/cpp_src/PureParser.cpp
    ${REPO_ROOT}/c_wrapper/pure_parser.cpp
    ${REPO_ROOT}/PureParser/src/androidMain/cpp/pure_parser_jni.cpp
)

target_include_directories(
    pure_parser
    PRIVATE
    ${REPO_ROOT}/cpp_src
    ${REPO_ROOT}/c_wrapper
    ${JNI_INCLUDE_DIRS}
)

target_compile_features(pure_parser PRIVATE cxx_std_17)

set_target_properties(pure_parser PROPERTIES OUTPUT_NAME pureparser)

if(APPLE)
    if(CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64")
        set_target_properties(pure_parser PROPERTIES OSX_ARCHITECTURES x86_64)
    elseif(CMAKE_OSX_ARCHITECTURES STREQUAL "arm64")
        set_target_properties(pure_parser PROPERTIES OSX_ARCHITECTURES arm64)
    endif()
endif()

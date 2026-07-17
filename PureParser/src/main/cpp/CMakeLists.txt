cmake_minimum_required(VERSION 3.22.1)

project("pure_parser")

set(PURE_PARSER_ROOT ${CMAKE_CURRENT_LIST_DIR}/../../../..)

add_library(
    pure_parser
    SHARED
    ${PURE_PARSER_ROOT}/cpp_src/PureScanner.cpp
    ${PURE_PARSER_ROOT}/cpp_src/PureParser.cpp
    ${PURE_PARSER_ROOT}/c_wrapper/pure_parser.cpp
    ${CMAKE_CURRENT_LIST_DIR}/../../androidMain/cpp/pure_parser_jni.cpp
)

target_include_directories(
    pure_parser
    PRIVATE
    ${PURE_PARSER_ROOT}/cpp_src
    ${PURE_PARSER_ROOT}/c_wrapper
)

target_compile_features(pure_parser PRIVATE cxx_std_17)

set_target_properties(pure_parser PROPERTIES OUTPUT_NAME pureparser)

set_target_properties(pure_parser PROPERTIES OUTPUT_NAME pureparser)

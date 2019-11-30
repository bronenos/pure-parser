cmake_minimum_required(VERSION 3.15)
project(PureParser)

set(CMAKE_CXX_STANDARD 17)

add_library(PureParser PureParser.cpp PureParser.h main.cpp)
add_executable(PureParser-check PureParser.cpp PureParser.h main.cpp)

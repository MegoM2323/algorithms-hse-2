cmake_minimum_required(VERSION 3.14)
project(HyperLogLog CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2")

add_executable(hyperloglog src/main.cpp)
target_include_directories(hyperloglog PRIVATE src)

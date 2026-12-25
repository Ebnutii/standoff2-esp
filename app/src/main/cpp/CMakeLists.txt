cmake_minimum_required(VERSION 3.22.1)
project(so2esp)
add_library(so2esp SHARED esp.cpp jni_bridge.cpp)
target_link_libraries(so2esp log android)

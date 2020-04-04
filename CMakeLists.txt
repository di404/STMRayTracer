cmake_minimum_required(VERSION 3.10)
project(STMRayTracer LANGUAGES CXX)

find_package(SDL2 CONFIG REQUIRED)

add_executable(STMRayTracer STMRayTracer/STMRayTracer.cpp)
target_compile_features(STMRayTracer PRIVATE cxx_std_14)
if(WIN32)
    target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2)

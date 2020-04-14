cmake_minimum_required(VERSION 3.10)
project(STMRayTracer LANGUAGES CXX)

find_package(SDL2 CONFIG REQUIRED)

add_executable(STMRayTracer STMRayTracer/STMRayTracer.cpp STMRayTracer/image.cpp)
target_compile_features(STMRayTracer PRIVATE cxx_std_14)
if(WIN32)
    target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2)

add_custom_command(TARGET STMRayTracer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/STMRayTracer/earth.jpg" "$<TARGET_FILE_DIR:STMRayTracer>/earth.jpg")

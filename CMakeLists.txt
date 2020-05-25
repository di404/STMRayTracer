cmake_minimum_required(VERSION 3.14...3.17)
project(STMRayTracer LANGUAGES C CXX)

find_package(SDL2 CONFIG REQUIRED)
find_package(Threads REQUIRED)

add_executable(STMRayTracer STMRayTracer/STMRayTracer.cpp STMRayTracer/image.cpp)
target_compile_features(STMRayTracer PRIVATE cxx_std_14)
if(WIN32)
    target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2main)
endif()
target_link_libraries(STMRayTracer PRIVATE SDL2::SDL2 Threads::Threads)

add_custom_command(TARGET STMRayTracer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/STMRayTracer/earth.jpg"
    "${CMAKE_CURRENT_SOURCE_DIR}/STMRayTracer/teapot.obj"
    "${CMAKE_CURRENT_SOURCE_DIR}/STMRayTracer/photo_studio_01_1k.hdr"
    "$<TARGET_FILE_DIR:STMRayTracer>")

include(FetchContent)
FetchContent_Declare(imgui
    URL https://codeload.github.com/ocornut/imgui/tar.gz/refs/tags/v1.76
    URL_HASH SHA256=e482dda81330d38c87bd81597cacaa89f05e20ed2c4c4a93a64322e97565f6dc)
FetchContent_MakeAvailable(imgui)

find_package(OpenGL REQUIRED)
set(backends ${imgui_SOURCE_DIR}/examples)
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${backends}/imgui_impl_sdl.cpp
    ${backends}/imgui_impl_opengl3.cpp
    ${backends}/libs/gl3w/GL/gl3w.c)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${backends} ${backends}/libs/gl3w)
target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_LOADER_GL3W)
target_link_libraries(imgui PUBLIC SDL2::SDL2 OpenGL::GL ${CMAKE_DL_LIBS})
if(APPLE)
    target_link_libraries(imgui PRIVATE "-framework CoreFoundation")
endif()
target_link_libraries(STMRayTracer PRIVATE imgui)

FetchContent_Declare(json
    URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.8.0
    URL_HASH SHA256=7d0edf65f2ac7390af5e5a0b323b31202a6c11d744a74b588dc30f5a8c9865ba)
FetchContent_GetProperties(json)
if(NOT json_POPULATED)
    FetchContent_Populate(json)
endif()
target_include_directories(STMRayTracer PRIVATE ${json_SOURCE_DIR}/single_include)

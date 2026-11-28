cmake_minimum_required(VERSION 3.10)
project(assist_imgui_gl)

set(CMAKE_CXX_STANDARD 17)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_gl REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core assist_imgui assist_gl)

assist_create_plugin(${PROJECT_NAME}
    persistence [[silent]]
    gui [[OpenGlViewer|OpenGL Viewer]]
    auto-load [[
assist_imgui
assist_gl
]])
            

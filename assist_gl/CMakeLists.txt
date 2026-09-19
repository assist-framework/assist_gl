cmake_minimum_required(VERSION 3.10)
project(assist_gl)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

cmake_policy(SET CMP0003 NEW)

file(GLOB_RECURSE HEADER_FILES
    "src/assist/*.h"
    "src/assist/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/assist/*.cpp"
)

find_package(assist_core REQUIRED)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

find_package(GLEW REQUIRED)
include_directories(${GLEW_INCLUDE_DIRS})

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} assist_core OpenGL::GL OpenGL::GLU GLEW::GLEW)

assist_create_plugin(${PROJECT_NAME})

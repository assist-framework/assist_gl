cmake_minimum_required(VERSION 3.5)
project(ros2_gl)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

#file(GLOB_RECURSE HEADER_FILES
#    "src/*.h"
#    "src/*.inl"
#)
#
#file(GLOB_RECURSE SOURCE_FILES
#    "src/*.cpp"
#)

file(GLOB_RECURSE HEADER_FILES
    "src/*/GLRenderingFrame.h"
    "src/*/VisualModel.h"
    "src/*/VisualFactory.h"

)

file(GLOB_RECURSE SOURCE_FILES
    "src/*/initPlugin.cpp"
    "src/*/VisualFactory.cpp"
    "src/*/VisualParams.cpp"
)

find_package(ros2_flow REQUIRED)
find_package(ros2_glfw REQUIRED)
find_package(ros2_imgui REQUIRED)
find_package(GLEW REQUIRED)
include_directories(${GLEW_INCLUDE_DIRS})

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
#target_link_libraries(${PROJECT_NAME} ros2_flow ros2_flow_glfw glut GL GLU GLEW)
target_link_libraries(${PROJECT_NAME} ros2_flow ros2_glfw  ros2_imgui glut GL GLU GLEW)

create_package()

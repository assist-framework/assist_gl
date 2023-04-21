cmake_minimum_required(VERSION 3.5)
project(assist_gl)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/assist/*.h"
    "src/assist/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/assist/*.cpp"
)

find_package(assist_core REQUIRED)
<<<<<<< Updated upstream
find_package(assist_glfw REQUIRED)
find_package(assist_imgui REQUIRED)
=======

>>>>>>> Stashed changes
find_package(GLEW REQUIRED)
include_directories(${GLEW_INCLUDE_DIRS})

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
<<<<<<< Updated upstream
target_link_libraries(${PROJECT_NAME} assist_core assist_glfw  assist_imgui GL GLU GLEW)
=======
target_link_libraries(${PROJECT_NAME} assist_core GL GLU GLEW)
>>>>>>> Stashed changes

create_package()

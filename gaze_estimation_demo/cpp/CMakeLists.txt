# Copyright (C) 2018-2024 Intel Corporation
# SPDX-License-Identifier: Apache-2.0
#

set(SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../shaders")
set(IMAGES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../images")
file(GLOB_RECURSE SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)
file(GLOB_RECURSE HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp)

find_package(realsense2 REQUIRED)

add_demo(NAME gaze_estimation_demo
    SOURCES ${SOURCES}
    HEADERS ${HEADERS}
    INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/include"
    DEPENDENCIES monitors)

target_include_directories(gaze_estimation_demo PRIVATE ${realsense2_INCLUDE_DIRS})
target_link_libraries(gaze_estimation_demo PRIVATE ${realsense2_LIBRARY})

add_custom_target(copy_shaders_target
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${SHADER_DIR}"
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/shaders"
        #"${CMAKE_BINARY_DIR}/shaders"
    COMMENT "Copying shaders to output directory for Gaze Demo..."
)   
add_dependencies(gaze_estimation_demo copy_shaders_target)

add_custom_command(TARGET gaze_estimation_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${IMAGES_DIR}" 
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/images"
    COMMENT "Copying images to output directory for Gaze Demo..."
)

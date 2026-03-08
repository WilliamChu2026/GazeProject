# Copyright (C) 2018-2024 Intel Corporation
# SPDX-License-Identifier: Apache-2.0
#

set(SHADER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../shaders")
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
        #"$<TARGET_FILE_DIR:gaze_estimation_demo>/shaders"
        "${CMAKE_BINARY_DIR}/shaders"
    COMMENT "Copying shaders to output directory for Gaze Demo..."
)   

add_dependencies(gaze_estimation_demo copy_shaders_target)
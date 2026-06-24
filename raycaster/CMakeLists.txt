cmake_minimum_required(VERSION 3.22)
project(raycaster C ASM)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/cmake/32blit-sdk.cmake")
blit_executable(${PROJECT_NAME}
    "raycaster.c;assets.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

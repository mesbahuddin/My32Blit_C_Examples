cmake_minimum_required(VERSION 3.22)
project(jpeg C ASM)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/My32Blit_C.cmake")
blit_executable(${PROJECT_NAME}
    "jpeg.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

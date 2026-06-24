cmake_minimum_required(VERSION 3.22)
project(serial-debug C ASM)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/My32Blit_C.cmake")
blit_executable(${PROJECT_NAME}
    "serial-debug.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

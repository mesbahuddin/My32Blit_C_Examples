cmake_minimum_required(VERSION 3.22)
project(05_motion_and_input C ASM)
if(NOT DEFINED BLIT_SDK_DIR)
    get_filename_component(BLIT_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_AtlasOs/kernel/src" ABSOLUTE)
endif()
include("${BLIT_SDK_DIR}/My32Blit_C.cmake")
blit_executable(${PROJECT_NAME}
    "05_motion_and_input.c;../common/syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../common")

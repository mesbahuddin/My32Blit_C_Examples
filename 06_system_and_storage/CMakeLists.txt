cmake_minimum_required(VERSION 3.22)
project(06_system_and_storage C ASM)
if(NOT DEFINED BLIT_SDK_DIR)
    get_filename_component(BLIT_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_AtlasOs/kernel/src" ABSOLUTE)
endif()
include("${BLIT_SDK_DIR}/My32Blit_C.cmake")
blit_executable(${PROJECT_NAME}
    "06_system_and_storage.c;../common/syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../common")

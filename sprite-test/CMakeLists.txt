cmake_minimum_required(VERSION 3.22)
project(sprite-test C ASM)
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/My32Blit_C.cmake")
blit_executable(${PROJECT_NAME}
    "sprite-test.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)
blit_assets_yaml(${PROJECT_NAME} "${CMAKE_CURRENT_SOURCE_DIR}/assets.yml")

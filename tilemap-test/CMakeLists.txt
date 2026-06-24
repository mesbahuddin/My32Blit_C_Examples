cmake_minimum_required(VERSION 3.22)
project(tilemap-test C ASM)

# Set the path to the My32Blit_C engine
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/cmake/32blit-sdk.cmake")

# Standard blit executable definition
blit_executable(${PROJECT_NAME}
    "tilemap-test.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

# Build the assets
blit_assets_yaml(tilemap-test assets.yml)

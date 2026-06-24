cmake_minimum_required(VERSION 3.22)
project(tunnel C ASM)

# Set the path to the My32Blit_C engine
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/cmake/32blit-sdk.cmake")

# Standard blit executable definition
blit_executable(${PROJECT_NAME}
    "tunnel.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

# Build the assets
blit_assets_yaml(tunnel assets.yml)

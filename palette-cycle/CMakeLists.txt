cmake_minimum_required(VERSION 3.22)
project(palette-cycle C ASM)

# Set the path to the My32Blit_C engine
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/cmake/32blit-sdk.cmake")

# Standard blit executable definition
blit_executable(${PROJECT_NAME}
    "palette-cycle.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

# Build the assets
blit_assets_yaml(palette-cycle assets.yml)

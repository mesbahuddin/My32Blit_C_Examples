cmake_minimum_required(VERSION 3.22)
project(text C ASM)

# Set the path to the My32Blit_C engine
include("${CMAKE_CURRENT_SOURCE_DIR}/../../My32Blit_C/cmake/32blit-sdk.cmake")

# Build the custom font
# blit_assets_yaml must be called AFTER blit_executable
blit_executable(${PROJECT_NAME}
    "text.c;syscalls.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/metadata.yml"
)

blit_assets_yaml(text assets.yml)

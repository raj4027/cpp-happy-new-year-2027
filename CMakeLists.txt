
cmake_minimum_required(VERSION 3.20)

project(HappyNewYear2027 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Disable raylib examples
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

# Configure raylib for WebAssembly
if(EMSCRIPTEN)
    set(PLATFORM Web CACHE STRING "" FORCE)
endif()

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
)

FetchContent_MakeAvailable(raylib)

# Application executable
add_executable(hny2027
    src/main.cpp
)

target_link_libraries(
    hny2027
    PRIVATE raylib
)

# WebAssembly configuration
if(EMSCRIPTEN)

    target_compile_definitions(
        hny2027
        PRIVATE PLATFORM_WEB
    )

    set_target_properties(
        hny2027
        PROPERTIES
        SUFFIX ".html"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/dist"
    )

    target_link_options(
        hny2027 
        PRIVATE
        "-sUSE_GLFW=3"
        "-sASYNCIFY"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sASSERTIONS=1"
        "--preload-file"
        "${CMAKE_SOURCE_DIR}/assets/audio@assets/audio"
)

endif()

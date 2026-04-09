cmake_minimum_required(VERSION 3.20)
project(Chess3D C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Release build by default for performance
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Optimization flags
if(MSVC)
    add_compile_options(/O2 /W3)
else()
    add_compile_options(-O2 -Wall -Wextra)
endif()

# ── Fetch GLFW ──────────────────────────────────────────────
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.3.10
)
FetchContent_MakeAvailable(glfw)

# ── Find OpenGL ─────────────────────────────────────────────
find_package(OpenGL REQUIRED)

# ── Source files ────────────────────────────────────────────
set(SOURCES
    src/main.c
    src/chess_logic.c
    src/renderer.c
    src/ai.c
    src/input.c
)

set(HEADERS
    src/chess_logic.h
    src/renderer.h
    src/ai.h
    src/input.h
)

# ── Executable ──────────────────────────────────────────────
add_executable(Chess3D ${SOURCES} ${HEADERS})

target_include_directories(Chess3D PRIVATE src)

# ── Link libraries ──────────────────────────────────────────
target_link_libraries(Chess3D PRIVATE glfw OpenGL::GL)

if(WIN32)
    target_link_libraries(Chess3D PRIVATE glu32)
elseif(APPLE)
    # macOS: GLU is part of the OpenGL framework
elseif(UNIX)
    target_link_libraries(Chess3D PRIVATE GLU m)
endif()

# Use math library on non-Windows
if(NOT WIN32)
    target_link_libraries(Chess3D PRIVATE m)
endif()

# ── Windows: hide console in Release ────────────────────────
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set_target_properties(Chess3D PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

include(FetchContent)

set(THIRDPARTY_DIR ${CMAKE_CURRENT_SOURCE_DIR})

# ---------------------------------------------------------------------------
# GLM (header-only linear algebra)
# ---------------------------------------------------------------------------
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    SOURCE_DIR     ${THIRDPARTY_DIR}/glm
)

set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glm)

# ---------------------------------------------------------------------------
# GLEW (OpenGL extension loader)
# ---------------------------------------------------------------------------
FetchContent_Declare(
    glew
    GIT_REPOSITORY https://github.com/Perlmint/glew-cmake.git
    GIT_TAG        glew-cmake-2.2.0
    SOURCE_DIR     ${THIRDPARTY_DIR}/glew
)

set(glew-cmake_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(GLEW_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(GLEW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLEW_BUILD_UTILS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glew)

# ---------------------------------------------------------------------------
# GLFW (window + OpenGL context)
# ---------------------------------------------------------------------------
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    SOURCE_DIR     ${THIRDPARTY_DIR}/glfw
)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# ---------------------------------------------------------------------------
# OpenGL (system / platform library)
# ---------------------------------------------------------------------------
find_package(OpenGL REQUIRED)

# Convenience target consumed by the application.
add_library(ThirdParty_OpenGL INTERFACE)
target_link_libraries(ThirdParty_OpenGL INTERFACE OpenGL::GL)

if(WIN32)
    target_link_libraries(ThirdParty_OpenGL INTERFACE opengl32)
endif()

add_library(ThirdParty::GLM ALIAS glm)
add_library(ThirdParty::GLEW ALIAS libglew_static)
add_library(ThirdParty::GLFW ALIAS glfw)
add_library(ThirdParty::OpenGL ALIAS ThirdParty_OpenGL)

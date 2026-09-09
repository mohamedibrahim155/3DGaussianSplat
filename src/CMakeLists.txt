# Drop new .cpp / .h files into src/ — they are picked up on the next build.
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

file(GLOB_RECURSE APP_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_executable(3DGaussianSplat
    ${APP_SOURCES}
    ${APP_HEADERS}
)

target_include_directories(3DGaussianSplat
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(3DGaussianSplat
    PRIVATE
        GLEW_STATIC
        WIN32_LEAN_AND_MEAN
        NOMINMAX
)

target_link_libraries(3DGaussianSplat
    PRIVATE
        ThirdParty::GLM
        ThirdParty::GLEW
        ThirdParty::GLFW
        ThirdParty::OpenGL
)

if(MSVC)
    target_compile_options(3DGaussianSplat PRIVATE /W4 /permissive-)
else()
    target_compile_options(3DGaussianSplat PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(3DGaussianSplat PROPERTIES
    OUTPUT_NAME "3DGaussianSplat"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:3DGaussianSplat>"
)

# Copy runtime assets next to the executable so relative paths like Shaders/ work.
add_custom_command(TARGET 3DGaussianSplat POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Shaders"
        "$<TARGET_FILE_DIR:3DGaussianSplat>/Shaders"
    COMMENT "Copying Shaders to output directory"
)
add_custom_command(TARGET 3DGaussianSplat POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Assets"
        "$<TARGET_FILE_DIR:3DGaussianSplat>/Assets"
    COMMENT "Copying Assets to output directory"
)

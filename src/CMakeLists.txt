set(SOURCE_DIR "Source")

set(SOURCES
        mandelbrot.c
)

# Add the executable target
add_executable(ShaderMandelbrot ${SOURCES})
set_target_properties(ShaderMandelbrot PROPERTIES OUTPUT_NAME prog.x)
target_include_directories(ShaderMandelbrot PRIVATE ${PROJECT_SOURCE_DIR}/external/raylib/src)
target_include_directories(ShaderMandelbrot PRIVATE ${PROJECT_SOURCE_DIR}/external/)



target_link_libraries(ShaderMandelbrot raylib)

# Checks if OSX and links appropriate frameworks (only required on MacOS)
if (APPLE)
    target_link_libraries(${PROJECT_NAME} "-framework IOKit")
    target_link_libraries(${PROJECT_NAME} "-framework Cocoa")
    target_link_libraries(${PROJECT_NAME} "-framework OpenGL")
endif()






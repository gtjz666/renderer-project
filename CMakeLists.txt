cmake_minimum_required(VERSION 3.24)
project(RendererLab VERSION 0.1.0 LANGUAGES C CXX)
find_package(Git QUIET)
set(LAB_SOURCE_REVISION "unknown")
if(Git_FOUND)
    execute_process(COMMAND ${GIT_EXECUTABLE} describe --always --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE LAB_SOURCE_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(FetchContent)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    URL https://codeload.github.com/glfw/glfw/zip/a74efa0d5628b74adc0426af4c5710e287fa7c2c
    URL_HASH SHA256=f14bfe88b244a759e3c6ce0f981acde81a1cb21cbc5b25b0277f2d0120364854
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_Declare(imgui
    URL https://codeload.github.com/ocornut/imgui/zip/f5befd2d29e66809cd1110a152e375a7f1981f06
    URL_HASH SHA256=e17c195c7b98a5edf5be1d034114a3920beb3c182e49384ed04ef7fab35fa702
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(glfw imgui)
find_package(OpenGL REQUIRED)
add_library(imgui_lib STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui_lib PUBLIC glfw OpenGL::GL)
add_executable(renderer_lab src/app/main.cpp src/rendering/Gpu.cpp src/rendering/Renderer.cpp)
target_include_directories(renderer_lab PRIVATE src)
target_include_directories(renderer_lab SYSTEM PRIVATE ${glfw_SOURCE_DIR}/deps)
target_link_libraries(renderer_lab PRIVATE imgui_lib)
target_compile_definitions(renderer_lab PRIVATE LAB_SOURCE_REVISION="${LAB_SOURCE_REVISION}")
if(MSVC)
    target_compile_options(renderer_lab PRIVATE /W4 /utf-8)
else()
    target_compile_options(renderer_lab PRIVATE -Wall -Wextra -Wpedantic)
    if(WIN32)
        target_link_options(renderer_lab PRIVATE -municode -static-libgcc -static-libstdc++)
    endif()
endif()
add_custom_command(TARGET renderer_lab POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:renderer_lab>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:renderer_lab>/shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:renderer_lab>/licenses
    COMMAND ${CMAKE_COMMAND} -E copy ${glfw_SOURCE_DIR}/LICENSE.md $<TARGET_FILE_DIR:renderer_lab>/licenses/GLFW.txt
    COMMAND ${CMAKE_COMMAND} -E copy ${imgui_SOURCE_DIR}/LICENSE.txt $<TARGET_FILE_DIR:renderer_lab>/licenses/ImGui.txt
    COMMAND ${CMAKE_COMMAND} -E copy ${glfw_SOURCE_DIR}/deps/glad/gl.h $<TARGET_FILE_DIR:renderer_lab>/licenses/glad-generated-header.txt
    COMMAND ${CMAKE_COMMAND} -E copy ${glfw_SOURCE_DIR}/deps/stb_image_write.h $<TARGET_FILE_DIR:renderer_lab>/licenses/stb_image_write.txt)
include(CTest)
if(BUILD_TESTING)
    add_executable(math_tests tests/math_tests.cpp)
    target_include_directories(math_tests PRIVATE src)
    target_compile_definitions(math_tests PRIVATE LAB_MODEL_PATH="${CMAKE_CURRENT_SOURCE_DIR}/assets/models/stanford-bunny.ply")
    add_test(NAME math_and_wave_invariants COMMAND math_tests)
endif()

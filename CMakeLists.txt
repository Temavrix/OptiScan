cmake_minimum_required(VERSION 3.10)
project(OptiScan)
cmake_policy(SET CMP0072 NEW)

find_package(OpenCV REQUIRED)
find_package(glfw3 REQUIRED)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/dependencies/imgui)
# ImGui source files
set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp

    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

add_executable(OptiScan
    src/optiscan.cpp
    resources.rc
    ${IMGUI_SOURCES}
)

target_include_directories(OptiScan PRIVATE
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

target_link_libraries(OptiScan 
    ${OpenCV_LIBS}
    wlanapi
    ole32
    glfw
    opengl32
    gdi32
)
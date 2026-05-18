cmake_minimum_required(VERSION 3.10)
project(OptiScan)
cmake_policy(SET CMP0072 NEW)

find_package(OpenCV REQUIRED)

add_executable(OptiScan
    src/optiscan.cpp
)

target_link_libraries(OptiScan 
    ${OpenCV_LIBS}
    wlanapi
    ole32
)
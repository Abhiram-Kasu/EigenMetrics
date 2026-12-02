cmake_minimum_required(VERSION 3.20)

project(jacobisvd_vs_bdcsvd LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(${PROJECT_NAME} src/main.cpp)
add_executable(svd_summary src/summarize.cpp)

target_include_directories(${PROJECT_NAME} SYSTEM PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/eigen"
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    EIGEN_DONT_PARALLELIZE
    EIGENMETRICS_COMPILER="${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}"
)

cmake_minimum_required(VERSION 3.20)
project(treasury_pca LANGUAGES CXX)

find_package(Eigen3 REQUIRED NO_MODULE)

add_executable(treasury_pca treasury_pca.cpp)
target_compile_features(treasury_pca PRIVATE cxx_std_20)
set_target_properties(treasury_pca PROPERTIES CXX_EXTENSIONS OFF)
target_link_libraries(treasury_pca PRIVATE Eigen3::Eigen)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(treasury_pca PRIVATE -Wall -Wextra -Wpedantic)
endif()

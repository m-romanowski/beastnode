cmake_minimum_required(VERSION 3.24)

project(beastnode_package_consumer LANGUAGES CXX)

find_package(beastnode CONFIG REQUIRED)

add_executable(beastnode_package_consumer main.cpp)
target_link_libraries(beastnode_package_consumer PRIVATE beastnode::beastnode)
target_compile_features(beastnode_package_consumer PRIVATE cxx_std_17)

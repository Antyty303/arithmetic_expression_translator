cmake_minimum_required(VERSION 3.20)
project(arithmetic_expression_translator VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)

add_subdirectory(3rdparty/my_libcpp)
add_subdirectory(src)
add_subdirectory(app)

if(BUILD_TESTING)
    set(BUILD_GMOCK            OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST          OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON  CACHE BOOL "" FORCE)
    add_subdirectory(3rdparty/gtest)

    add_subdirectory(tests)
endif()
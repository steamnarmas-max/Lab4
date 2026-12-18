cmake_minimum_required(VERSION 3.16)

project(lab4_allocators LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(lab4
    main.cpp
    PoolAllocator.hpp
    MyList.hpp
)

target_include_directories(lab4 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})


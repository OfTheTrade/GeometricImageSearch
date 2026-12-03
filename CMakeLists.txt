cmake_minimum_required(VERSION 3.16)
project(geometricimagesearch LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Output directory is build/
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/build")

# Find all *.cpp files in source/ 
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp")

# Executable lies in program/(search.cpp) -> output binary: build/verify
add_executable(verify
    program/search.cpp
    ${SOURCES}
)

# Compiler flags (-O3 for vectorization/speed + strict warnings)
target_compile_options(verify PRIVATE -O3 -march=native -Werror -Wextra -Wpedantic)

# Include directory is include/
target_include_directories(verify PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Link with OpenCV and OpenMP
find_package(OpenCV REQUIRED)

target_include_directories(verify PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(verify PRIVATE ${OpenCV_LIBS})
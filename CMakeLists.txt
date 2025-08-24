cmake_minimum_required(VERSION 3.16)
project(qb-server)

set(CMAKE_CXX_STANDARD 23)

file(GLOB srcs src/*.cpp)
add_executable(qb-server ${srcs})
target_compile_options(qb-server PRIVATE -Wall -Wextra)
target_link_libraries(qb-server PRIVATE ssl crypto)

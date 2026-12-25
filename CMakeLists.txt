cmake_minimum_required(VERSION 3.16)
project(tcp_chat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(server src/server/main.cpp)
add_executable(client src/client/main.cpp)

add_library(frame_codec src/common/frame_codec.cpp)
target_include_directories(frame_codec PUBLIC include)
target_link_libraries(server PRIVATE frame_codec)
target_link_libraries(client PRIVATE frame_codec)

enable_testing()
add_executable(test_frame_codec tests/test_frame_codec.cpp)
target_link_libraries(test_frame_codec PRIVATE frame_codec)
add_test(NAME frame_codec COMMAND test_frame_codec)

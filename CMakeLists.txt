cmake_minimum_required(VERSION 3.10)
project(ThinkBeforeYouEat CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
    add_compile_options(/W3)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(pacman_server
    src/main.cpp
    src/maze.cpp
    src/bfs.cpp
    src/dfs.cpp
    src/dijkstra.cpp
    src/dp.cpp
    src/greedy.cpp
    src/hash.cpp
    src/strmatch.cpp
    src/server.cpp
    src/game.cpp
)

target_include_directories(pacman_server PRIVATE src)

if(WIN32)
    target_link_libraries(pacman_server PRIVATE ws2_32)
endif()

# Make sure the frontend is found relative to the binary
add_custom_command(TARGET pacman_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/frontend"
        "$<TARGET_FILE_DIR:pacman_server>/frontend"
)

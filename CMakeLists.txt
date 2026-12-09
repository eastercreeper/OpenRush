cmake_minimum_required(VERSION 3.20)

project(OpenRush)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL3 REQUIRED)
find_package(nlohmann_json REQUIRED)

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(OpenRush
        src/main.cpp
        src/song.cpp
        src/chart.cpp
        src/gameplay.cpp
        src/renderer.cpp
        src/audio.cpp
        src/song_manager.cpp
)

target_include_directories(OpenRush PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/includes
        ${CMAKE_CURRENT_SOURCE_DIR}/external
)

target_link_libraries(OpenRush PRIVATE
        SDL3::SDL3
        nlohmann_json::nlohmann_json

        OpenGL::GL
        GLEW::GLEW
        glm::glm
)
cmake_minimum_required(VERSION 3.20)

project(
	minecraftpp 
	VERSION 0.0.1
	LANGUAGES C CXX 
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/include/glfw)

add_library(glad STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/glad/src/glad.c
)
target_include_directories(glad SYSTEM PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/glad/include
)

add_library(FastNoiseLite INTERFACE
)
target_include_directories(FastNoiseLite SYSTEM INTERFACE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include/FastNoiseLite
)

add_library(stb INTERFACE
)
target_include_directories(stb SYSTEM INTERFACE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include/stb
)

add_library(glm INTERFACE
)
target_include_directories(glm SYSTEM INTERFACE 
  ${CMAKE_CURRENT_SOURCE_DIR}/include/glm
)

add_executable(minecraftpp
  src/main.cpp
  src/shader.cpp
  src/camera.cpp
  src/chunk.cpp
  src/world.cpp
)

target_link_libraries(minecraftpp PRIVATE
  glm
  glfw
  glad
  FastNoiseLite
  stb
)

target_compile_options(minecraftpp PRIVATE
  -Wall
  -Wextra
  -Werror
  -Wpedantic
  -Wconversion
  -Wdouble-promotion
  -Wunreachable-code
  -Wshadow
  -O3
  -g
)

install(TARGETS minecraftpp DESTINATION .)

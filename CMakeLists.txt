cmake_minimum_required(VERSION 3.20)
project(FeelingLoopy LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# find_package(SDL3 REQUIRED)
# find_package(SDL3_image REQUIRED)

add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)
add_subdirectory(vendored/SDL_image EXCLUDE_FROM_ALL)

add_executable(main
  ./src/main.cpp
  ./src/engine.cpp
  ./src/scaling.cpp
  ./src/entity.cpp
  ./src/collision.cpp
  ./src/collision_handler.cpp
  ./src/collision_utils.cpp
  ./src/movement_handler.cpp
  ./src/physics.cpp
  ./src/input.cpp
  ./src/input_handler.cpp
  ./src/structs.cpp
  ./src/timeline.cpp
)

target_include_directories(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/headers)

target_link_libraries(main PRIVATE SDL3_image::SDL3_image SDL3::SDL3)

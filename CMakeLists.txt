cmake_minimum_required(VERSION 3.28)
project(algorithm_visualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
  GIT_TAG v7.0.3
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(ftxui)

add_executable(algoviz src/main.cpp)
target_link_libraries(algoviz PRIVATE ftxui::component ftxui::dom ftxui::screen)
target_compile_options(algoviz PRIVATE -Wall -Wextra -Wpedantic)

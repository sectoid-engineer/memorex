cmake_minimum_required(VERSION 3.10)

project(Memorex)

include(FetchContent)
FetchContent_Declare(
  yaml-cpp
  GIT_REPOSITORY https://github.com/jbeder/yaml-cpp.git
  GIT_TAG 0.8.0
)
FetchContent_MakeAvailable(yaml-cpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Memorex WIN32 src/main.cpp)

# Add Win32 libraries
target_link_libraries(Memorex user32 gdi32 shell32 yaml-cpp)

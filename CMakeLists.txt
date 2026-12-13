cmake_minimum_required(VERSION 3.28)

project(core_wars 
  VERSION 0.1.0 
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)



option(
  BUILD_UNIT_TESTS
  "Enable building tests." 
  OFF
)

add_subdirectory(src)

add_executable(core_wars)
target_sources(core_wars PRIVATE main.cpp)
target_compile_options(core_wars PRIVATE -Wall -Werror -Wpedantic)
target_link_libraries(core_wars core_wars_lib::core_wars_lib)

if(BUILD_UNIT_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
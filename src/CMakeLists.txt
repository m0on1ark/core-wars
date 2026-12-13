add_library(core_wars_lib)
add_library(core_wars_lib::core_wars_lib ALIAS core_wars_lib)

target_compile_options(core_wars_lib PRIVATE -Wall -Werror -Wpedantic)


target_sources(core_wars_lib PRIVATE 
  ${CMAKE_CURRENT_SOURCE_DIR}/core.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/parser.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/visualizer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/vm.cpp
)

target_sources(core_wars_lib PUBLIC 
  FILE_SET HEADERS 
  BASE_DIRS ${PROJECT_SOURCE_DIR}/include
  FILES 
    ${PROJECT_SOURCE_DIR}/include/core.hpp
    ${PROJECT_SOURCE_DIR}/include/game.hpp
    ${PROJECT_SOURCE_DIR}/include/instruction.hpp
    ${PROJECT_SOURCE_DIR}/include/parser.hpp
    ${PROJECT_SOURCE_DIR}/include/visualizer.hpp
    ${PROJECT_SOURCE_DIR}/include/vm.hpp
    ${PROJECT_SOURCE_DIR}/include/warrior.hpp
)
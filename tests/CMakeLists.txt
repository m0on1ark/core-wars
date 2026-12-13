include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG        v1.14.0
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(core_wars_tests)

target_sources(core_wars_tests
  PRIVATE
    core.test.cpp
    parser.test.cpp
    vm.test.cpp
    warrior.test.cpp
)

target_link_libraries(core_wars_tests PRIVATE 
  gtest_main
  core_wars_lib::core_wars_lib
)

include(GoogleTest)
gtest_discover_tests(core_wars_tests)
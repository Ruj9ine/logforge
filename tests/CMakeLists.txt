find_package(GTest QUIET)
if(NOT GTest_FOUND)
  include(FetchContent)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723)  # v1.17.0
  FetchContent_MakeAvailable(googletest)
endif()

add_executable(logforge_tests test_log_level.cpp test_timestamp.cpp test_parser.cpp test_line_reader.cpp test_filter.cpp test_formatter.cpp test_stats.cpp test_options.cpp test_cli.cpp test_pipeline.cpp test_bounded_queue.cpp)
target_link_libraries(logforge_tests PRIVATE logforge_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(logforge_tests DISCOVERY_TIMEOUT 60)

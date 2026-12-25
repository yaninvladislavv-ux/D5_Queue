cmake_minimum_required(VERSION 3.16)
project(D5Queue VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(thread_safe_queue STATIC src/ThreadSafeQueue.cpp)
target_include_directories(thread_safe_queue PUBLIC include)
target_link_libraries(thread_safe_queue PUBLIC Threads::Threads)

add_executable(queue_demo app/main.cpp)
target_link_libraries(queue_demo PRIVATE thread_safe_queue)

add_executable(queue_benchmark benchmark/benchmark.cpp)
target_link_libraries(queue_benchmark PRIVATE thread_safe_queue)



include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(queue_tests tests/queue_tests.cpp)
    if(TARGET GTest::gtest_main)
        target_link_libraries(queue_tests PRIVATE thread_safe_queue GTest::gtest_main)
    elseif(TARGET GTest::Main)
        target_link_libraries(queue_tests PRIVATE thread_safe_queue GTest::Main)
    else()
        target_link_libraries(queue_tests PRIVATE thread_safe_queue gtest_main)
    endif()
    include(GoogleTest)
    gtest_discover_tests(queue_tests PROPERTIES TIMEOUT 20)
endif()

# Fetch GoogleTest
include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
# Prevent GTest from overriding MSVC runtime settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
SET(INSTALL_GTEST "OFF")
FetchContent_MakeAvailable(googletest)

# Test Executable
add_executable(LogicAST_tests
    expression_test.cpp
)

# Link libraries
target_link_libraries(LogicAST_tests
    PRIVATE
        LogicAST
        gtest_main
)

# Compile settings for tests
target_compile_features(LogicAST_tests PRIVATE cxx_std_23)

# Register with CTest
include(GoogleTest)
gtest_discover_tests(LogicAST_tests)

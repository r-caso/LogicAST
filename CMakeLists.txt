cmake_minimum_required(VERSION 3.21)
project(LogicAST
    VERSION 1.0.0
    DESCRIPTION "C++ Abstract Syntax Tree library for logical expressions"
    HOMEPAGE_URL "https://github.com/r-caso/LogicAST"
    LANGUAGES CXX
)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only INTERFACE library target
add_library(LogicAST INTERFACE)

# Require C++23 standard for consumers of the interface
target_compile_features(LogicAST INTERFACE cxx_std_23)

target_include_directories(LogicAST INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# Install rules
include(GNUInstallDirs)

install(TARGETS LogicAST
    EXPORT LogicASTTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install headers matching namespace directory
install(DIRECTORY include/LogicAST/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/LogicAST
)

# Export targets to be used by CMake package config
install(EXPORT LogicASTTargets
    FILE LogicASTTargets.cmake
    NAMESPACE LogicAST::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/LogicAST
)

# Write version file and configure config file for find_package(LogicAST)
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/LogicASTConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/LogicASTConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/LogicASTConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/LogicAST
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/LogicASTConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/LogicASTConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/LogicAST
)

# Unit Testing
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
    add_subdirectory(tests)
endif()

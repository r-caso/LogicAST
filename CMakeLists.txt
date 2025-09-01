cmake_minimum_required(VERSION 3.25)
project(LogicAST
    VERSION 0.1.0
    DESCRIPTION "C++ Abstract Syntax Tree library for logical expressions"
    HOMEPAGE_URL "https://github.com/r-caso/LogicAST"
    LANGUAGES CXX
)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(Expression)
target_sources(Expression PRIVATE
    "src/expression/core.cpp"
    "src/expression/first_order.cpp"
    "src/expression/propositional.cpp"
)
target_include_directories(Expression PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include/LogicAST>
)
set_target_properties(Expression PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

add_library(Formatter)
target_sources(Formatter PRIVATE "src/formatter/formatters.cpp")
target_include_directories(Formatter PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include/LogicAST>
)
target_link_libraries(Formatter PUBLIC Expression)
set_target_properties(Formatter PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

add_library(LogicAST INTERFACE)
target_link_libraries(LogicAST INTERFACE Expression Formatter)

# Install
include(GNUInstallDirs)
install(TARGETS Expression Formatter LogicAST
    EXPORT LogicASTTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)
install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/LogicAST
)

# Config
install(EXPORT LogicASTTargets
    FILE LogicASTTargets.cmake
    NAMESPACE LogicAST::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/LogicAST
)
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

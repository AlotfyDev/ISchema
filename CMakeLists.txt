# ============================================================================
# ISchema Framework - CMakeLists.txt
# ============================================================================
# CMake build configuration for the ISchema Framework
# ============================================================================

cmake_minimum_required(VERSION 3.15)

# Project information
project(ISchemaFramework
    VERSION 2.0.0
    DESCRIPTION "Enterprise-grade schema management framework for C++ applications"
    LANGUAGES CXX
)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ============================================================================
# Options and Configuration
# ============================================================================

option(BUILD_TESTS "Build test suite" OFF)
option(BUILD_EXAMPLES "Build usage examples" ON)
option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(ENABLE_REGISTRY "Enable interprocess schema registry" ON)
option(ENABLE_SHARED_MEMORY "Enable Windows FileMaps support" ON)

# ============================================================================
# Dependencies
# ============================================================================

# Find required packages
find_package(nlohmann_json REQUIRED)

# Windows specific settings
if(WIN32)
    # Enable Windows FileMaps support
    if(ENABLE_SHARED_MEMORY)
        add_definitions(-DENABLE_SHARED_MEMORY)
    endif()

    # Set Windows-specific compiler flags
    add_compile_definitions(_WIN32_WINNT=0x0A00)  # Windows 10
    add_compile_definitions(WIN32_LEAN_AND_MEAN)
endif()

# ============================================================================
# Source Files
# ============================================================================

# Core interface files
set(INTERFACE_FILES
    ISchema.hpp
    ISchemaV2.hpp
)

# POD data structures (Layer 1)
set(STRUCT_FILES
    src/structs/FieldData.hpp
    src/structs/SchemaData.hpp
    src/structs/ValidationData.hpp
    src/structs/SharedMemoryData.hpp
    src/structs/TypeMappingData.hpp
)

# Toolbox classes (Layer 2)
set(TOOLBOX_FILES
    src/toolbox/SchemaToolbox.hpp
    src/toolbox/FieldToolbox.hpp
    src/toolbox/ValidationToolbox.hpp
    src/toolbox/SerializationToolbox.hpp
    src/toolbox/MemoryToolbox.hpp
    src/toolbox/SharedMemoryToolbox.hpp
    src/toolbox/CStructToolbox.hpp
)

# Stateful wrapper classes (Layer 3)
set(STATEFUL_FILES
    src/stateful/StatefulSchema.hpp
    src/stateful/SchemaV2.hpp
    src/stateful/FieldMapper.hpp
)

# Manager and coordinator classes
set(MANAGER_FILES
    src/managers/SchemaManagerV2.hpp
    src/managers/SchemaRegistry.hpp
    src/managers/CStructGenerator.hpp
)

# Adapter classes for compatibility
set(ADAPTER_FILES
    src/adapters/SchemaAdapter.hpp
)

# Utility and example files
set(UTILITY_FILES
    src/utils/SchemaUsageExample.hpp
)

# Documentation files
set(DOC_FILES
    docs/ARCHITECTURE_GUIDE.md
    docs/DEVELOPMENT_PLAN.md
    docs/FILE_STRUCTURE.md
    README.md
    github_setup.md
)

# ============================================================================
# Create Library Target
# ============================================================================

# Collect all header files for the library
set(ALL_HEADERS
    ${INTERFACE_FILES}
    ${STRUCT_FILES}
    ${TOOLBOX_FILES}
    ${STATEFUL_FILES}
    ${MANAGER_FILES}
    ${ADAPTER_FILES}
    ${UTILITY_FILES}
)

# Create interface library (header-only by default)
add_library(ISchemaFramework INTERFACE)

# Add include directories
target_include_directories(ISchemaFramework INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

# Link dependencies
target_link_libraries(ISchemaFramework INTERFACE
    nlohmann_json::nlohmann_json
)

# Set target properties
set_target_properties(ISchemaFramework PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME ISchema
)

# ============================================================================
# Installation
# ============================================================================

include(GNUInstallDirs)

# Install headers
install(FILES ${INTERFACE_FILES}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ISchemaFramework
)

# Install the library target
install(TARGETS ISchemaFramework
    EXPORT ISchemaFrameworkTargets
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Install CMake configuration files
install(EXPORT ISchemaFrameworkTargets
    FILE ISchemaFrameworkTargets.cmake
    NAMESPACE ISchemaFramework::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ISchemaFramework
)

# Create and install package configuration file
include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/ISchemaFrameworkConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/ISchemaFrameworkConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ISchemaFramework
    PATH_VARS CMAKE_INSTALL_INCLUDEDIR
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/ISchemaFrameworkConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/ISchemaFrameworkConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/ISchemaFrameworkConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ISchemaFramework
)

# ============================================================================
# Examples (Optional)
# ============================================================================

if(BUILD_EXAMPLES)
    add_executable(SchemaUsageExample
        src/utils/SchemaUsageExample.hpp
        examples/main.cpp
    )

    target_link_libraries(SchemaUsageExample PRIVATE
        ISchemaFramework
    )

    # Copy documentation to build directory for reference
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/README.md
        ${CMAKE_CURRENT_BINARY_DIR}/README.md COPYONLY)

    foreach(doc_file ${DOC_FILES})
        get_filename_component(doc_name ${doc_file} NAME)
        configure_file(${doc_file}
            ${CMAKE_CURRENT_BINARY_DIR}/docs/${doc_name} COPYONLY)
    endforeach()
endif()

# ============================================================================
# Tests (Optional)
# ============================================================================

if(BUILD_TESTS)
    enable_testing()

    # Add Google Test (if available)
    find_package(GTest QUIET)

    if(GTest_FOUND)
        add_executable(ISchemaTests
            tests/test_main.cpp
            tests/test_schema_toolbox.cpp
            tests/test_stateful_schema.cpp
            tests/test_schema_registry.cpp
            tests/test_interprocess.cpp
        )

        target_link_libraries(ISchemaTests PRIVATE
            ISchemaFramework
            GTest::gtest_main
        )

        include(GoogleTest)
        gtest_discover_tests(ISchemaTests)

        # Copy test data
        configure_file(tests/test_data.json
            ${CMAKE_CURRENT_BINARY_DIR}/test_data.json COPYONLY)
    else()
        message(WARNING "Google Test not found. Tests will not be built.")
    endif()
endif()

# ============================================================================
# Documentation
# ============================================================================

# Custom target for documentation
add_custom_target(docs
    COMMAND ${CMAKE_COMMAND} -E echo "Documentation available in docs/ directory"
    SOURCES ${DOC_FILES}
)

# ============================================================================
# Package Configuration
# ============================================================================

# Create package
set(CPACK_PACKAGE_NAME "ISchemaFramework")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION "Enterprise-grade schema management framework for C++ applications")
set(CPACK_PACKAGE_VENDOR "AlotfyDev")
set(CPACK_PACKAGE_CONTACT "contact@alotfydev.com")

# Windows specific packaging
if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    set(CPACK_PACKAGE_INSTALL_DIRECTORY "ISchemaFramework")
    set(CPACK_NSIS_MODIFY_PATH ON)
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
endif()

# Linux specific packaging
if(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB;RPM")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "AlotfyDev")
    set(CPACK_RPM_PACKAGE_LICENSE "MIT")
endif()

include(CPack)

# ============================================================================
# Build Summary
# ============================================================================

message(STATUS "============================================================================")
message(STATUS "ISchema Framework - Build Configuration Summary")
message(STATUS "============================================================================")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Build Tests: ${BUILD_TESTS}")
message(STATUS "Build Examples: ${BUILD_EXAMPLES}")
message(STATUS "Shared Libraries: ${BUILD_SHARED_LIBS}")
message(STATUS "Registry Enabled: ${ENABLE_REGISTRY}")
message(STATUS "Shared Memory: ${ENABLE_SHARED_MEMORY}")
message(STATUS "Install Prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "============================================================================")
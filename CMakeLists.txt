cmake_minimum_required(VERSION 3.14)

option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(MEXEM_BUILD_TESTS "Build mexem tests" ON)

project(mexem VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

find_package(Threads REQUIRED)
find_package(mlog REQUIRED)
find_package(mlaunch REQUIRED)
find_package(msafety REQUIRED)

include(CMakePackageConfigHelpers)
include(GNUInstallDirs)

set(MEXEM_SOURCES
    src/node_registry.cpp
    src/orchestrator.cpp
    src/status_monitor.cpp
    src/cli.cpp
)

if(BUILD_SHARED_LIBS)
    add_library(mexem SHARED ${MEXEM_SOURCES})
    set_target_properties(mexem PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION 1
        POSITION_INDEPENDENT_CODE ON
    )
else()
    add_library(mexem STATIC ${MEXEM_SOURCES})
    set_target_properties(mexem PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION 1
    )
endif()

target_include_directories(mexem PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(mexem PUBLIC
    Threads::Threads
    mlaunch::mlaunch
    msafety::msafety
    mlog::mlog
)

# CLI executable
add_executable(mexem_cli src/main.cpp)
target_link_libraries(mexem_cli PRIVATE mexem)

# Export mexem target
export(TARGETS mexem NAMESPACE mexem:: FILE mexemTargets.cmake)

install(TARGETS mexem
    EXPORT mexemTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(EXPORT mexemTargets
    FILE mexemTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mexem
)

install(TARGETS mexem_cli RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/mexemConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cmake/mexemConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mexem
)

install(FILES ${CMAKE_CURRENT_BINARY_DIR}/cmake/mexemConfig.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/mexem
)

if(MEXEM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

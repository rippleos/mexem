cmake_minimum_required(VERSION 3.14)
project(mexem VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(MEXEM_BUILD_TESTS "Build mexem tests" ON)

# mlog dependency
set(MLOG_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../mlog" CACHE PATH "mlog root directory")
if(EXISTS "${MLOG_ROOT}/build/libmlog.so")
    set(MLOG_LIBRARY "${MLOG_ROOT}/build/libmlog.so")
else()
    set(MLOG_LIBRARY "${MLOG_ROOT}/src/libmlog.so")
endif()
set(MLOG_INCLUDE_DIR "${MLOG_ROOT}/include")
set(CJSON_ROOT "${MLOG_ROOT}/thirdparty/cJSON")

add_library(mlog::mlog SHARED IMPORTED)
set_target_properties(mlog::mlog PROPERTIES
    IMPORTED_LOCATION "${MLOG_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MLOG_INCLUDE_DIR}"
)

# mlaunch dependency
set(MLAUNCH_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../mlaunch" CACHE PATH "mlaunch root directory")
if(EXISTS "${MLAUNCH_ROOT}/build/libmlaunch.so")
    set(MLAUNCH_LIBRARY "${MLAUNCH_ROOT}/build/libmlaunch.so")
else()
    set(MLAUNCH_LIBRARY "${MLAUNCH_ROOT}/src/libmlaunch.so")
endif()
set(MLAUNCH_INCLUDE_DIR "${MLAUNCH_ROOT}/include")

add_library(mlaunch::mlaunch SHARED IMPORTED)
set_target_properties(mlaunch::mlaunch PROPERTIES
    IMPORTED_LOCATION "${MLAUNCH_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MLAUNCH_INCLUDE_DIR}"
)

# msafety dependency
set(MSAFETY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../msafety" CACHE PATH "msafety root directory")
if(EXISTS "${MSAFETY_ROOT}/build/libmsafety.so")
    set(MSAFETY_LIBRARY "${MSAFETY_ROOT}/build/libmsafety.so")
else()
    set(MSAFETY_LIBRARY "${MSAFETY_ROOT}/src/libmsafety.so")
endif()
set(MSAFETY_INCLUDE_DIR "${MSAFETY_ROOT}/include")

add_library(msafety::msafety SHARED IMPORTED)
set_target_properties(msafety::msafety PROPERTIES
    IMPORTED_LOCATION "${MSAFETY_LIBRARY}"
    INTERFACE_INCLUDE_DIRECTORIES "${MSAFETY_INCLUDE_DIR}"
)

include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MLOG_INCLUDE_DIR}
    ${MLAUNCH_INCLUDE_DIR}
    ${MSAFETY_INCLUDE_DIR}
    ${CJSON_ROOT}
)

set(MEXEM_SOURCES
    src/node_registry.cpp
    src/orchestrator.cpp
    src/status_monitor.cpp
    src/cli.cpp
)

add_library(mexem SHARED ${MEXEM_SOURCES})
target_link_libraries(mexem
    mlaunch::mlaunch
    msafety::msafety
    mlog::mlog
    pthread
)
target_include_directories(mexem PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
set_target_properties(mexem PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

# CLI executable
add_executable(mexem_cli src/main.cpp)
target_link_libraries(mexem_cli mexem)
set_target_properties(mexem_cli PROPERTIES OUTPUT_NAME "mexem")

install(TARGETS mexem
    LIBRARY DESTINATION lib
)
install(TARGETS mexem_cli
    RUNTIME DESTINATION bin
)
install(DIRECTORY include/ DESTINATION include)

if(MEXEM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()

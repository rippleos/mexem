add_executable(test_types test_types.cpp)
target_link_libraries(test_types
    mexem
    pthread
)

add_executable(test_node_registry test_node_registry.cpp)
target_link_libraries(test_node_registry
    mexem
    pthread
)

add_executable(test_orchestrator test_orchestrator.cpp)
target_link_libraries(test_orchestrator
    mexem
    pthread
)

add_executable(test_status_monitor test_status_monitor.cpp)
target_link_libraries(test_status_monitor
    mexem
    msafety::msafety
    pthread
)

add_executable(test_cli test_cli.cpp)
target_link_libraries(test_cli
    mexem
    pthread
)

add_executable(test_functional_groups test_functional_groups.cpp)
target_link_libraries(test_functional_groups
    mexem
    pthread
)

add_executable(test_e2e_integration test_e2e_integration.cpp)
target_link_libraries(test_e2e_integration
    mexem
    msafety::msafety
    pthread
)

add_test(NAME test_types COMMAND test_types)
add_test(NAME test_node_registry COMMAND test_node_registry)
add_test(NAME test_orchestrator COMMAND test_orchestrator)
add_test(NAME test_status_monitor COMMAND test_status_monitor)
add_test(NAME test_cli COMMAND test_cli)
add_test(NAME test_functional_groups COMMAND test_functional_groups)
add_test(NAME test_e2e_integration COMMAND test_e2e_integration)

enable_testing()

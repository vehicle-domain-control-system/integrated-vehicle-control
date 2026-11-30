cmake_minimum_required(VERSION 3.16)

project(vehicle_state_manager_host_tests C)

enable_testing()

add_executable(test_vehicle_state_manager
    test_vehicle_state_manager.c
    ../../src/application/vehicle_state_manager.c
)

target_include_directories(test_vehicle_state_manager PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_vehicle_state_manager PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_vehicle_state_manager PRIVATE /W4)
else()
    target_compile_options(test_vehicle_state_manager PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME vehicle_state_manager COMMAND test_vehicle_state_manager)

add_executable(test_request_manager
    test_request_manager.c
    ../../src/application/request_manager.c
)

target_include_directories(test_request_manager PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_request_manager PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_request_manager PRIVATE /W4)
else()
    target_compile_options(test_request_manager PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME request_manager COMMAND test_request_manager)

add_executable(test_command_manager
    test_command_manager.c
    ../../src/application/command_manager.c
)

target_include_directories(test_command_manager PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_command_manager PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_command_manager PRIVATE /W4)
else()
    target_compile_options(test_command_manager PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME command_manager COMMAND test_command_manager)

add_executable(test_result_manager
    test_result_manager.c
    ../../src/application/result_manager.c
)

target_include_directories(test_result_manager PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_result_manager PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_result_manager PRIVATE /W4)
else()
    target_compile_options(test_result_manager PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME result_manager COMMAND test_result_manager)

add_executable(test_domain_request_coordinator
    test_domain_request_coordinator.c
    ../../src/application/domain_request_coordinator.c
    ../../src/application/request_manager.c
    ../../src/application/command_manager.c
    ../../src/application/result_manager.c
    ../../src/interface/domain_interface_core.c
)

target_include_directories(test_domain_request_coordinator PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_domain_request_coordinator PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_domain_request_coordinator PRIVATE /W4)
else()
    target_compile_options(test_domain_request_coordinator PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_request_coordinator COMMAND test_domain_request_coordinator)

add_executable(test_domain_interface_core
    test_domain_interface_core.c
    ../../src/interface/domain_interface_core.c
)

target_include_directories(test_domain_interface_core PRIVATE
    ../../src/interface
)

target_compile_definitions(test_domain_interface_core PRIVATE
    DOMAIN_IF_CORE_TEST=1
)

set_target_properties(test_domain_interface_core PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_domain_interface_core PRIVATE /W4)
else()
    target_compile_options(test_domain_interface_core PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_interface_core COMMAND test_domain_interface_core)

add_executable(test_c2_rx_binding
    test_domain_interface_result_binding.c
    ../../src/application/domain_interface_result_binding.c
    ../../src/application/result_manager.c
    ../../src/interface/domain_interface_core.c
)

target_include_directories(test_c2_rx_binding PRIVATE
    ../../src/application
    ../../src/interface
)

set_target_properties(test_c2_rx_binding PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_c2_rx_binding PRIVATE /W4)
else()
    target_compile_options(test_c2_rx_binding PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_interface_result_binding
         COMMAND test_c2_rx_binding)

add_executable(test_domain_network_bringup
    test_domain_network_bringup.c
    ../../src/board/domain_network_bringup.c
)

target_include_directories(test_domain_network_bringup PRIVATE
    ../../src/board
    fakes
)

set_target_properties(test_domain_network_bringup PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_domain_network_bringup PRIVATE /W4)
else()
    target_compile_options(test_domain_network_bringup PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_network_bringup COMMAND test_domain_network_bringup)

add_executable(test_domain_network_bootstrap
    test_domain_network_bootstrap.c
    ../../src/board/domain_network_bootstrap.c
    ../../src/board/domain_network_bringup.c
)

target_include_directories(test_domain_network_bootstrap PRIVATE
    ../../src/board
    fakes
)

set_target_properties(test_domain_network_bootstrap PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_domain_network_bootstrap PRIVATE /W4)
else()
    target_compile_options(test_domain_network_bootstrap PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_network_bootstrap COMMAND test_domain_network_bootstrap)

add_executable(test_domain_uart_diagnostic_bootstrap
    test_domain_uart_diagnostic_bootstrap.c
    ../../src/board/domain_uart_diagnostic_bootstrap.c
)

target_include_directories(test_domain_uart_diagnostic_bootstrap PRIVATE
    ../../src/board
    fakes
)

set_target_properties(test_domain_uart_diagnostic_bootstrap PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(MSVC)
    target_compile_options(test_domain_uart_diagnostic_bootstrap PRIVATE /W4)
else()
    target_compile_options(test_domain_uart_diagnostic_bootstrap PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
    )
endif()

add_test(NAME domain_uart_diagnostic_bootstrap
         COMMAND test_domain_uart_diagnostic_bootstrap)

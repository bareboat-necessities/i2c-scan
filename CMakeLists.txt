cmake_minimum_required(VERSION 3.16)

project(i2c-scan VERSION 0.1.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)

function(configure_scanner target)
    target_sources(${target} PRIVATE src/main.cpp src/device_catalog.cpp)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_definitions(${target} PRIVATE I2C_SCAN_VERSION="${PROJECT_VERSION}")
    set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
endfunction()

add_executable(i2c-scan)
configure_scanner(i2c-scan)
install(TARGETS i2c-scan RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(BUILD_TESTING)
    add_executable(i2c-scan-simulated tests/simulated_i2c.cpp)
    configure_scanner(i2c-scan-simulated)
    target_link_options(i2c-scan-simulated PRIVATE
        "LINKER:--wrap=ioctl" "LINKER:--wrap=__ioctl_time64")

    add_test(NAME i2c-scan-cli
        COMMAND ${CMAKE_COMMAND}
            -DSCANNER=$<TARGET_FILE:i2c-scan>
            -DVERSION=${PROJECT_VERSION}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_cli.cmake)
    add_test(NAME i2c-scan-probes
        COMMAND ${CMAKE_COMMAND}
            -DSCANNER=$<TARGET_FILE:i2c-scan-simulated>
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/check_probes.cmake)
endif()

function(check_probes mode expected_status expected_addresses expected_error)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "I2C_SCAN_TEST_MODE=${mode}" "${SCANNER}" ${ARGN} /dev/null
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL expected_status)
        message(FATAL_ERROR "Unexpected status ${result} for ${mode}: ${output}${error}")
    endif()

    string(REGEX MATCHALL "Found Address 0x[0-9a-f]+" found "${output}")
    string(REPLACE "Found Address " "" found "${found}")
    if(NOT found STREQUAL expected_addresses)
        message(FATAL_ERROR "Unexpected addresses for ${mode}: ${found}. Expected ${expected_addresses}.")
    endif()
    if(expected_error STREQUAL "")
        if(NOT error STREQUAL "")
            message(FATAL_ERROR "Unexpected stderr for ${mode}: ${error}")
        endif()
    elseif(NOT error MATCHES "${expected_error}")
        message(FATAL_ERROR "Missing expected stderr for ${mode}: ${error}")
    endif()

    set(probe_output "${output}" PARENT_SCOPE)
endfunction()

check_probes(both 0 "0x8;0x36;0x50;0x68;0x77" "")
if(NOT probe_output MATCHES "  AMG8833:  IR Thermal Camera Breakout" OR
   NOT probe_output MATCHES "  DS3231:  Extremely Accurate RTC/TCXO/Crystal" OR
   NOT probe_output MATCHES "  BME280:  Temp/Barometric/Humidity")
    message(FATAL_ERROR "Missing candidate descriptions: ${probe_output}")
endif()
string(REGEX MATCHALL "  MAX17048:" repeated_candidate "${probe_output}")
list(LENGTH repeated_candidate candidate_count)
if(NOT candidate_count EQUAL 2)
    message(FATAL_ERROR "Expected both MAX17048 catalog entries")
endif()

check_probes(both 0 "0x0;0x3;0x8;0x36;0x50;0x68;0x77;0x78;0x7f" "" --all-addresses)
check_probes(read-only 0 "0x36;0x50" "lacks SMBus quick-write support")
check_probes(quick-only 0 "0x8;0x68;0x77" "lacks SMBus read-byte support")
check_probes(none 1 "" "supports neither SMBus read-byte nor SMBus quick-write probes")
check_probes(select-error 1 "0x8;0x36;0x50" "cannot select I2C address 0x68")

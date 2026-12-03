execute_process(COMMAND "${SCANNER}" --help
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0 OR NOT output MATCHES "Usage: i2c-scan" OR NOT error STREQUAL "")
    message(FATAL_ERROR "Unexpected help (status ${result}): ${output}${error}")
endif()

execute_process(COMMAND "${SCANNER}" --version
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT result EQUAL 0 OR NOT output STREQUAL "i2c-scan ${VERSION}\n" OR NOT error STREQUAL "")
    message(FATAL_ERROR "Unexpected version (status ${result}): ${output}${error}")
endif()

function(check_cli_error expected_error)
    execute_process(COMMAND "${SCANNER}" ${ARGN}
        RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL 1 OR NOT output STREQUAL "" OR NOT error MATCHES "${expected_error}")
        message(FATAL_ERROR "Unexpected error for '${ARGN}' (status ${result}): ${output}${error}")
    endif()
endfunction()

check_cli_error("unknown option --unsupported" --unsupported)
check_cli_error("BUS must be a decimal bus number or an absolute device path" bus)
check_cli_error("expected at most one BUS" 1 2)
check_cli_error("cannot open /dev/null/i2c" /dev/null/i2c)
check_cli_error("cannot query I2C adapter capabilities" /dev/null)

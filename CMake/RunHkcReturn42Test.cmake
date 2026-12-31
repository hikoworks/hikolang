# Compile test_data/return42 with hkc and check the exit code of the program.

# Remove the output of previous runs, so that a stale executable can not pass.
file(REMOVE_RECURSE "${OUTPUT_DIR}")

execute_process(
    COMMAND "${HKC}" "--source-dir=${SOURCE_DIR}" "--output-dir=${OUTPUT_DIR}"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "0")
    message(FATAL_ERROR "hkc failed: ${result}")
endif()

execute_process(
    COMMAND "${OUTPUT_DIR}/return42${EXECUTABLE_SUFFIX}"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "5")
    message(FATAL_ERROR "Expected return42 to exit with 5, got: ${result}")
endif()

execute_process(
    COMMAND "${OUTPUT_DIR}/return11${EXECUTABLE_SUFFIX}"
    RESULT_VARIABLE result)
if(NOT result STREQUAL "5")
    message(FATAL_ERROR "Expected return11 to exit with 5, got: ${result}")
endif()

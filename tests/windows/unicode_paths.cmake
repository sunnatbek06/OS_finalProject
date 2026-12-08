cmake_minimum_required(VERSION 3.21)

file(MAKE_DIRECTORY "${RESULT_DIR}" "${BIN_DIR}")
file(COPY "${SIM}" "${TOOLS}" DESTINATION "${BIN_DIR}")

# The copied tools must find and launch the copied simulator by its Unicode path.
execute_process(COMMAND "${BIN_DIR}/spacecraft_tools.exe" demo --output "."
  WORKING_DIRECTORY "${RESULT_DIR}" COMMAND_ERROR_IS_FATAL ANY TIMEOUT 100)

# The simulator must also open a Unicode CSV path when it receives --events.
execute_process(COMMAND "${BIN_DIR}/spacecraft_sim.exe" --duration 9 --run-id unicode_events
  --emergency-interval 100 --events "교신 기록.csv"
  WORKING_DIRECTORY "${RESULT_DIR}" OUTPUT_FILE "${RESULT_DIR}/stdout.txt" ERROR_FILE "${RESULT_DIR}/diagnostics.txt"
  COMMAND_ERROR_IS_FATAL ANY TIMEOUT 60)
execute_process(COMMAND "${BIN_DIR}/spacecraft_tools.exe" validate "${RESULT_DIR}/교신 기록.csv"
  "${RESULT_DIR}/diagnostics.txt" --duration 9 COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${BIN_DIR}/spacecraft_tools.exe" analyze "${RESULT_DIR}/교신 기록.csv"
  "${RESULT_DIR}/교신 요약.csv" COMMAND_ERROR_IS_FATAL ANY)
message(STATUS "Windows executable lookup, event output, and analysis passed in Korean-language paths.")

cmake_minimum_required(VERSION 3.20)

file(MAKE_DIRECTORY "${RESULT_DIR}")
if(USE_EVENTS_FILE)
  execute_process(COMMAND "${SIM}" --duration 9 --policy "${POLICY}" --run-id "${CASE_NAME}"
    --emergency-interval "${INTERVAL}" --service-us "${SERVICE}" --telemetry-queue "${DEPTH}"
    --events "${RESULT_DIR}/events.csv"
    OUTPUT_FILE "${RESULT_DIR}/stdout.txt" ERROR_FILE "${RESULT_DIR}/diagnostics.txt"
    TIMEOUT 75 RESULT_VARIABLE exit_code)
else()
  execute_process(COMMAND "${SIM}" --duration 9 --policy "${POLICY}" --run-id "${CASE_NAME}"
    --emergency-interval "${INTERVAL}" --service-us "${SERVICE}" --telemetry-queue "${DEPTH}"
    OUTPUT_FILE "${RESULT_DIR}/events.csv" ERROR_FILE "${RESULT_DIR}/diagnostics.txt"
    TIMEOUT 75 RESULT_VARIABLE exit_code)
endif()
if(NOT exit_code STREQUAL "0")
  file(READ "${RESULT_DIR}/diagnostics.txt" diagnostics)
  message(FATAL_ERROR "${CASE_NAME} exited with ${exit_code}\n${diagnostics}")
endif()

execute_process(COMMAND "${TOOLS}" validate "${RESULT_DIR}/events.csv"
  "${RESULT_DIR}/diagnostics.txt" --duration 9 COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${TOOLS}" analyze "${RESULT_DIR}/events.csv"
  "${RESULT_DIR}/summary.csv" COMMAND_ERROR_IS_FATAL ANY)

file(READ "${RESULT_DIR}/events.csv" events)
if("${POLICY}" STREQUAL "dynamic")
  set(ascentPriorities "2,3")
  set(otherPriorities "3,2")
elseif("${POLICY}" STREQUAL "static")
  set(ascentPriorities "3,2")
  set(otherPriorities "3,2")
elseif("${POLICY}" STREQUAL "equal")
  set(ascentPriorities "2,2")
  set(otherPriorities "2,2")
elseif("${POLICY}" STREQUAL "inverted")
  set(ascentPriorities "1,4")
  set(otherPriorities "1,4")
endif()
foreach(phase ASCENT LAUNCH ORBIT_INSERTION)
  if("${phase}" STREQUAL "ASCENT")
    set(priorities "${ascentPriorities}")
  else()
    set(priorities "${otherPriorities}")
  endif()
  if(NOT events MATCHES ",${phase},phase,priority_update,0,${priorities}[\r\n]")
    message(FATAL_ERROR "Missing or incorrect ${POLICY} priorities in ${phase}")
  endif()
endforeach()

file(STRINGS "${RESULT_DIR}/summary.csv" summary)
list(LENGTH summary summary_count)
if(summary_count LESS 12)
  message(FATAL_ERROR "Expected a complete mission summary")
endif()

execute_process(COMMAND "${TOOLS}" demo --executable "${SIM}" --output "${RESULT_DIR}"
  COMMAND_ERROR_IS_FATAL ANY TIMEOUT 145)
file(READ "${RESULT_DIR}/index.html" report)
foreach(phrase "Dynamic priorities" "Static priorities" "trace validation" "P95 ticks")
  if(NOT report MATCHES "${phrase}")
    message(FATAL_ERROR "Missing dashboard content: ${phrase}")
  endif()
endforeach()
foreach(run dynamic_demo_r1 static_demo_r1)
  execute_process(COMMAND "${TOOLS}" validate "${RESULT_DIR}/${run}.csv"
    "${RESULT_DIR}/${run}.txt" --duration 9 COMMAND_ERROR_IS_FATAL ANY)
endforeach()

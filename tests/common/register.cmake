function(add_mission case policy service depth interval events_file)
  add_test(NAME "${case}" COMMAND "${CMAKE_COMMAND}"
    "-DSIM=$<TARGET_FILE:spacecraft_sim>" "-DTOOLS=$<TARGET_FILE:spacecraft_tools>"
    "-DRESULT_DIR=${CMAKE_CURRENT_BINARY_DIR}/evidence/${case}"
    "-DCASE_NAME=${case}" "-DPOLICY=${policy}" "-DSERVICE=${service}"
    "-DDEPTH=${depth}" "-DINTERVAL=${interval}" "-DUSE_EVENTS_FILE=${events_file}"
    -P "${PROJECT_SOURCE_DIR}/tests/common/mission.cmake")
  set_tests_properties("${case}" PROPERTIES TIMEOUT 90 RESOURCE_LOCK scheduler)
endfunction()

function(add_platform_tests platform)
  add_test(NAME "${platform}_cli" COMMAND spacecraft_tools check-cli
    "$<TARGET_FILE:spacecraft_sim>" "${CMAKE_CURRENT_BINARY_DIR}/evidence/CLI with spaces")
  add_test(NAME "${platform}_help" COMMAND spacecraft_sim_modular --help)
  set_tests_properties("${platform}_help" PROPERTIES PASS_REGULAR_EXPRESSION "Usage:")
  add_test(NAME "${platform}_investor_demo" COMMAND "${CMAKE_COMMAND}"
    "-DSIM=$<TARGET_FILE:spacecraft_sim>" "-DTOOLS=$<TARGET_FILE:spacecraft_tools>"
    "-DRESULT_DIR=${CMAKE_CURRENT_BINARY_DIR}/evidence/demo with spaces"
    -P "${PROJECT_SOURCE_DIR}/tests/common/demo.cmake")
  set_tests_properties("${platform}_cli" PROPERTIES TIMEOUT 25)
  set_tests_properties("${platform}_investor_demo" PROPERTIES TIMEOUT 155 RESOURCE_LOCK scheduler)
endfunction()

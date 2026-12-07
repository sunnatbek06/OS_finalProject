add_executable(test_spacecraft tests.c)
target_link_libraries(test_spacecraft PRIVATE spacecraft_evidence spacecraft_config)
spacecraft_warnings(test_spacecraft)
add_test(NAME c_unit COMMAND test_spacecraft "${CMAKE_CURRENT_BINARY_DIR}")
add_test(NAME archived_evidence COMMAND spacecraft_tools review
  "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/archived evidence")
set_tests_properties(archived_evidence PROPERTIES TIMEOUT 45
  PASS_REGULAR_EXPRESSION "Validated 72 archived missions")

if(TARGET spacecraft_sim)
  if(WIN32)
    add_subdirectory(windows)
  elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_subdirectory(linux)
  endif()
endif()

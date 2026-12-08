cmake_minimum_required(VERSION 3.20)

get_filename_component(source_dir "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(NOT DEFINED BUILD_DIR)
  set(BUILD_DIR "${source_dir}/build")
endif()
get_filename_component(build_dir "${BUILD_DIR}" ABSOLUTE)

if(CMAKE_HOST_WIN32)
  set(platform_options -G "Visual Studio 17 2022" -A x64)
  set(tools "${build_dir}/Release/spacecraft_tools.exe")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
  set(platform_options -DCMAKE_BUILD_TYPE=Release)
  set(tools "${build_dir}/spacecraft_tools")
else()
  message(FATAL_ERROR "Run the simulator tests on Windows or Linux. See docs/MACOS_SETUP.md for the macOS evidence tools.")
endif()

if(DEFINED PRESENTATION_RUNS AND
    (NOT PRESENTATION_RUNS MATCHES "^[1-9][0-9]*$" OR PRESENTATION_RUNS GREATER 20))
  message(FATAL_ERROR "PRESENTATION_RUNS must be between 1 and 20.")
endif()

execute_process(COMMAND "${CMAKE_COMMAND}" -S "${source_dir}" -B "${build_dir}" -DBUILD_TESTING=ON
  ${platform_options} COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_COMMAND}" --build "${build_dir}" --config Release --parallel 2
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${CMAKE_CTEST_COMMAND}" --test-dir "${build_dir}" -C Release
  --parallel 3 --output-on-failure --output-log "${build_dir}/CTest.log" COMMAND_ERROR_IS_FATAL ANY)

if(DEFINED PRESENTATION_RUNS)
  set(evidence_dir "${build_dir}/presentation")
  file(READ "${build_dir}/CTest.log" test_log)
  string(REGEX MATCH "100% tests passed(, 0 tests failed)? out of [1-9][0-9]*" test_result "${test_log}")
  if(NOT test_result)
    message(FATAL_ERROR "The CTest log did not confirm a completed test suite.")
  endif()

  execute_process(COMMAND "${tools}" benchmark --repetitions "${PRESENTATION_RUNS}"
    --output "${evidence_dir}" COMMAND_ERROR_IS_FATAL ANY)

  configure_file("${build_dir}/CTest.log" "${evidence_dir}/CTest.log" COPYONLY)
  configure_file("${build_dir}/Testing/Temporary/LastTest.log" "${evidence_dir}/LastTest.log" COPYONLY)
  cmake_host_system_information(RESULT host_info QUERY OS_NAME OS_RELEASE OS_PLATFORM)
  string(JOIN " / " host_info ${host_info})
  file(WRITE "${evidence_dir}/environment.txt" "Host: ${host_info}\nCMake: ${CMAKE_VERSION}\n")
  if(DEFINED ENV{GITHUB_SHA})
    file(APPEND "${evidence_dir}/environment.txt"
      "Source revision: $ENV{GITHUB_SHA}\nGitHub Actions run: $ENV{GITHUB_SERVER_URL}/$ENV{GITHUB_REPOSITORY}/actions/runs/$ENV{GITHUB_RUN_ID}\n")
  endif()

  file(READ "${evidence_dir}/summary.md" report)
  file(WRITE "${evidence_dir}/summary.md.tmp"
    "# Simulator presentation evidence\n\n"
    "**Native tests**\n\n${test_result}. [CTest log](CTest.log) · [Full test output](LastTest.log) · [Host details](environment.txt)\n\n"
    "${report}")
  file(RENAME "${evidence_dir}/summary.md.tmp" "${evidence_dir}/summary.md")
  message(STATUS "Presentation summary: ${evidence_dir}/summary.md")
endif()

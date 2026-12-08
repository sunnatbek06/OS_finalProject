cmake_minimum_required(VERSION 3.20)

get_filename_component(BUILD_DIR "${BUILD_DIR}" ABSOLUTE)
set(destination "${BUILD_DIR}/package")
file(MAKE_DIRECTORY "${destination}/bin")
set(bin "${BUILD_DIR}")
set(extension "")
if(PLATFORM STREQUAL "windows")
  set(bin "${BUILD_DIR}/${CONFIG}")
  set(extension ".exe")
endif()
file(COPY "${bin}/spacecraft_sim${extension}" "${bin}/spacecraft_tools${extension}"
  DESTINATION "${destination}/bin")
file(COPY "${BUILD_DIR}/tests/${PLATFORM}/evidence/demo with spaces/"
  DESTINATION "${destination}/demo")
file(COPY "${CMAKE_CURRENT_LIST_DIR}/../docs/INVESTOR_DEMO.md" DESTINATION "${destination}")
file(COPY "${BUILD_DIR}/FreeRTOS-LICENSE.md"
  DESTINATION "${destination}"
  FILE_PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ)

if(IS_DIRECTORY "${BUILD_DIR}/presentation")
  file(COPY "${BUILD_DIR}/presentation/" DESTINATION "${destination}/evidence")
endif()
file(COPY "${BUILD_DIR}/tests/${PLATFORM}/evidence/" DESTINATION "${destination}/evidence/test-cases"
  PATTERN "demo with spaces" EXCLUDE)

set(package_files bin demo evidence INVESTOR_DEMO.md FreeRTOS-LICENSE.md)
if(PLATFORM STREQUAL "linux")
  execute_process(COMMAND "${CMAKE_COMMAND}" -E tar czf spacecraft-linux.tar.gz --format=gnutar
    ${package_files} WORKING_DIRECTORY "${destination}" COMMAND_ERROR_IS_FATAL ANY)
else()
  execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf spacecraft-windows.zip --format=zip
    ${package_files} WORKING_DIRECTORY "${destination}" COMMAND_ERROR_IS_FATAL ANY)
endif()

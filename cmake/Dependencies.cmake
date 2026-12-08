include(FetchContent)
FetchContent_Declare(Catch2
  URL https://codeload.github.com/catchorg/Catch2/tar.gz/refs/tags/v3.5.2
  URL_HASH SHA256=269543a49eb76f40b3f93ff231d4c24c27a7e16c90e47d2e45bcc564de470c6e
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

FetchContent_Declare(JUCE
  URL https://codeload.github.com/juce-framework/JUCE/tar.gz/19edd538429c93d277bf95b55aaa7e3eb545f951
  URL_HASH SHA256=5be3406ca3c7e4e757b1ca4d8e9083024563ce05a3a675597adadbcc8f334e82
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

FetchContent_Declare(TracktionEngine
  URL https://codeload.github.com/Tracktion/tracktion_engine/tar.gz/0a5f4e6a5f53d09c89b414a44386a12df7fa1ec6
  URL_HASH SHA256=06536e8d5d68a22100bab0c8db59402638eded4b7c7decce19d71b511d587238
  SOURCE_SUBDIR modules
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)

# Steinberg ASIO SDK (GPLv3 open-source variant, dual-licensed). JUCE only needs
# the SDK headers at build time; they are extracted under build/ and are not
# redistributed with PRW. The global JUCE_ASIO definition must be visible to
# every target that compiles the JUCE device module, so it is set before the
# dependencies are made available.
option(PRW_ENABLE_ASIO "Build with ASIO support (downloads the Steinberg ASIO SDK headers)" ON)

if(PRW_ENABLE_ASIO AND WIN32)
  set(ASIO_SDK_URL "https://download.steinberg.net/sdk_downloads/ASIO-SDK_2.3.4_2025-10-15.zip")
  set(ASIO_SDK_SHA256 "d5ebf0c20dd2c5f43771fd0c1418f4b361bf52434ee670097cfa6b3a335e2eca")
  set(ASIO_SDK_ZIP "${CMAKE_BINARY_DIR}/_deps/asio-sdk.zip")
  set(ASIO_SDK_ROOT "${CMAKE_BINARY_DIR}/_deps/asio-sdk")

  if(EXISTS "${ASIO_SDK_ZIP}")
    file(SHA256 "${ASIO_SDK_ZIP}" asio_cached_hash)
    if(NOT asio_cached_hash STREQUAL "${ASIO_SDK_SHA256}")
      message(STATUS "ASIO SDK cached zip hash mismatch; deleting")
      file(REMOVE "${ASIO_SDK_ZIP}")
    endif()
  endif()

  if(NOT EXISTS "${ASIO_SDK_ZIP}")
    file(DOWNLOAD "${ASIO_SDK_URL}" "${ASIO_SDK_ZIP}" TIMEOUT 180 TLS_VERIFY ON STATUS asio_status)
    list(GET asio_status 0 asio_code)
    if(NOT asio_code EQUAL 0)
      if(EXISTS "${ASIO_SDK_ZIP}")
        file(REMOVE "${ASIO_SDK_ZIP}")
      endif()
      message(FATAL_ERROR "Could not download the ASIO SDK (${asio_status}). Re-run with -DPRW_ENABLE_ASIO=OFF to build WASAPI-only.")
    endif()
  endif()

  file(SHA256 "${ASIO_SDK_ZIP}" asio_hash)
  if(NOT asio_hash STREQUAL "${ASIO_SDK_SHA256}")
    file(REMOVE "${ASIO_SDK_ZIP}")
    message(FATAL_ERROR "ASIO SDK hash mismatch: ${asio_hash} != ${ASIO_SDK_SHA256}")
  endif()

  file(GLOB_RECURSE ASIO_HEADERS "${ASIO_SDK_ROOT}/asio.h")
  if(NOT ASIO_HEADERS)
    file(ARCHIVE_EXTRACT INPUT "${ASIO_SDK_ZIP}" DESTINATION "${ASIO_SDK_ROOT}")
    file(GLOB_RECURSE ASIO_HEADERS "${ASIO_SDK_ROOT}/asio.h")
  endif()

  if(NOT ASIO_HEADERS)
    message(FATAL_ERROR "ASIO SDK extraction did not produce common/asio.h")
  endif()

  get_filename_component(ASIO_INCLUDE_DIR "${ASIO_HEADERS}" DIRECTORY)
  message(STATUS "ASIO SDK headers: ${ASIO_INCLUDE_DIR}")

  include_directories("${ASIO_INCLUDE_DIR}")
  add_compile_definitions(JUCE_ASIO=1)
  message(STATUS "ASIO support enabled (JUCE_ASIO=1)")
else()
  message(STATUS "ASIO support disabled (PRW_ENABLE_ASIO=${PRW_ENABLE_ASIO}, WIN32=${WIN32})")
endif()

FetchContent_MakeAvailable(Catch2 JUCE TracktionEngine)

set(FLUIDSYNTH_PREBUILT_URL "https://api.github.com/repos/FluidSynth/fluidsynth/releases/assets/779177235")
set(FLUIDSYNTH_PREBUILT_SHA256 "5522023a247de0e7d27c7678733d5abe7a591ef3b5fa400a520b8b50e0ae3791")
set(FLUIDSYNTH_ZIP "${CMAKE_BINARY_DIR}/_deps/fluidsynth-prebuilt.zip")

if(EXISTS "${FLUIDSYNTH_ZIP}")
  file(SHA256 "${FLUIDSYNTH_ZIP}" fs_cached_hash)
  if(NOT fs_cached_hash STREQUAL "${FLUIDSYNTH_PREBUILT_SHA256}")
    message(STATUS "FluidSynth cached zip hash mismatch (${fs_cached_hash}); deleting")
    file(REMOVE "${FLUIDSYNTH_ZIP}")
  endif()
endif()

if(NOT EXISTS "${FLUIDSYNTH_ZIP}")
  file(DOWNLOAD "${FLUIDSYNTH_PREBUILT_URL}" "${FLUIDSYNTH_ZIP}"
       HTTPHEADER "Accept: application/octet-stream"
       TIMEOUT 180 TLS_VERIFY ON STATUS fs_status)
  list(GET fs_status 0 fs_code)
  if(NOT fs_code EQUAL 0)
    message(STATUS "CMake download failed: ${fs_status}")
    if(EXISTS "${FLUIDSYNTH_ZIP}")
      file(REMOVE "${FLUIDSYNTH_ZIP}")
    endif()
    message(STATUS "Falling back to PowerShell Invoke-WebRequest for FluidSynth prebuilt")
    execute_process(
      COMMAND powershell -NoProfile -Command "Invoke-WebRequest -Uri '${FLUIDSYNTH_PREBUILT_URL}' -Headers @{Accept='application/octet-stream'} -OutFile '${FLUIDSYNTH_ZIP}' -UseBasicParsing"
      RESULT_VARIABLE fs_ps_result)
    if(NOT fs_ps_result EQUAL 0)
      message(STATUS "PowerShell download failed (${fs_ps_result})")
      if(EXISTS "${FLUIDSYNTH_ZIP}")
        file(REMOVE "${FLUIDSYNTH_ZIP}")
      endif()
    endif()
  endif()
endif()

if(NOT EXISTS "${FLUIDSYNTH_ZIP}")
  message(FATAL_ERROR "FluidSynth prebuilt zip is missing; could not download ${FLUIDSYNTH_PREBUILT_URL}")
endif()

file(SHA256 "${FLUIDSYNTH_ZIP}" fs_final_hash)
if(NOT fs_final_hash STREQUAL "${FLUIDSYNTH_PREBUILT_SHA256}")
  file(REMOVE "${FLUIDSYNTH_ZIP}")
  message(FATAL_ERROR "FluidSynth prebuilt zip hash mismatch: ${fs_final_hash} != ${FLUIDSYNTH_PREBUILT_SHA256}")
endif()
message(STATUS "FluidSynth prebuilt zip verified (SHA256 ${fs_final_hash})")
set(FLUIDSYNTH_ROOT "${CMAKE_BINARY_DIR}/_deps/fluidsynth-prebuilt")
if(NOT EXISTS "${FLUIDSYNTH_ROOT}/include/fluidsynth.h")
  file(ARCHIVE_EXTRACT INPUT "${FLUIDSYNTH_ZIP}" DESTINATION "${FLUIDSYNTH_ROOT}")
endif()
set(FLUIDSYNTH_ROOT "${FLUIDSYNTH_ROOT}/fluidsynth-v2.6.3-win10-x64-cpp11")
add_library(FluidSynth::fluidsynth SHARED IMPORTED GLOBAL)
set_target_properties(FluidSynth::fluidsynth PROPERTIES
  IMPORTED_LOCATION "${FLUIDSYNTH_ROOT}/bin/libfluidsynth-3.dll"
  IMPORTED_IMPLIB "${FLUIDSYNTH_ROOT}/lib/libfluidsynth-3.lib"
  INTERFACE_INCLUDE_DIRECTORIES "${FLUIDSYNTH_ROOT}/include")

function(prw_copy_fluidsynth_dlls target)
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      "${FLUIDSYNTH_ROOT}/bin/libfluidsynth-3.dll"
      "${FLUIDSYNTH_ROOT}/bin/SDL3.dll"
      "${FLUIDSYNTH_ROOT}/bin/sndfile.dll"
      "$<TARGET_FILE_DIR:${target}>")
endfunction()

# ---------------------------------------------------------------------------
# sfizz (SFZ engine, BSD-2-Clause). The Windows x64 prebuilt is downloaded from
# a domestic GitHub mirror by default; override with -DPRW_SFIZZ_URL=...
option(PRW_ENABLE_SFIZZ "Build with the sfizz SFZ backend" ON)

if(PRW_ENABLE_SFIZZ AND WIN32)
  set(PRW_SFIZZ_URL "https://ghfast.top/https://github.com/sfztools/sfizz/releases/download/1.2.3/sfizz-1.2.3-win64.zip" CACHE STRING "sfizz win64 zip URL")
  set(SFIZZ_PREBUILT_SHA256 "7431cbe9b7f2e71a9ff4b12fbbe82c766dbf75b1eedecca627e7506cb06a9fcc")
  set(SFIZZ_ZIP "${CMAKE_BINARY_DIR}/_deps/sfizz-prebuilt.zip")
  set(SFIZZ_ROOT "${CMAKE_BINARY_DIR}/_deps/sfizz-prebuilt")

  if(EXISTS "${SFIZZ_ZIP}")
    file(SHA256 "${SFIZZ_ZIP}" sfizz_cached_hash)
    if(NOT sfizz_cached_hash STREQUAL "${SFIZZ_PREBUILT_SHA256}")
      message(STATUS "sfizz cached zip hash mismatch; deleting")
      file(REMOVE "${SFIZZ_ZIP}")
    endif()
  endif()

  if(NOT EXISTS "${SFIZZ_ZIP}")
    file(DOWNLOAD "${PRW_SFIZZ_URL}" "${SFIZZ_ZIP}" TIMEOUT 300 TLS_VERIFY ON STATUS sfizz_status)
    list(GET sfizz_status 0 sfizz_code)
    if(NOT sfizz_code EQUAL 0)
      if(EXISTS "${SFIZZ_ZIP}")
        file(REMOVE "${SFIZZ_ZIP}")
      endif()
      message(FATAL_ERROR "Could not download sfizz (${sfizz_status}). Set -DPRW_SFIZZ_URL to a reachable mirror or -DPRW_ENABLE_SFIZZ=OFF.")
    endif()
  endif()

  file(SHA256 "${SFIZZ_ZIP}" sfizz_final_hash)
  if(NOT sfizz_final_hash STREQUAL "${SFIZZ_PREBUILT_SHA256}")
    file(REMOVE "${SFIZZ_ZIP}")
    message(FATAL_ERROR "sfizz zip hash mismatch: ${sfizz_final_hash}")
  endif()

  if(NOT EXISTS "${SFIZZ_ROOT}/bin/Release/sfizz.dll")
    file(ARCHIVE_EXTRACT INPUT "${SFIZZ_ZIP}" DESTINATION "${SFIZZ_ROOT}")
  endif()

  if(NOT EXISTS "${SFIZZ_ROOT}/bin/Release/sfizz.dll")
    message(FATAL_ERROR "sfizz extraction did not produce bin/Release/sfizz.dll")
  endif()

  add_library(sfizz::sfizz SHARED IMPORTED GLOBAL)
  set_target_properties(sfizz::sfizz PROPERTIES
    IMPORTED_LOCATION "${SFIZZ_ROOT}/bin/Release/sfizz.dll"
    IMPORTED_IMPLIB "${SFIZZ_ROOT}/lib/Release/sfizz.lib"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/third_party/sfizz")
  message(STATUS "sfizz enabled: ${SFIZZ_ROOT}/bin/Release/sfizz.dll")

  function(prw_copy_sfizz_dlls target)
    add_custom_command(TARGET ${target} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SFIZZ_ROOT}/bin/Release/sfizz.dll"
        "$<TARGET_FILE_DIR:${target}>")
  endfunction()
else()
  message(STATUS "sfizz disabled (PRW_ENABLE_SFIZZ=${PRW_ENABLE_SFIZZ}, WIN32=${WIN32})")
endif()

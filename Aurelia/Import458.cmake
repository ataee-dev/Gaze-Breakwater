cmake_minimum_required(VERSION 3.20)
set(car "${CMAKE_CURRENT_LIST_DIR}/assets/F458.glb")
if(EXISTS "${car}")
    return()
endif()
find_program(NPX NAMES npx npx.cmd REQUIRED)
set(source "${CMAKE_CURRENT_BINARY_DIR}/ferrari-source.glb")
set(decoded "${CMAKE_CURRENT_BINARY_DIR}/ferrari-decoded.glb")
message(STATUS "Importing Ferrari 458 by vicent091036 (see assets/SOURCES.md)")
file(DOWNLOAD
    "https://raw.githubusercontent.com/mrdoob/three.js/6eec560494b0492cb72b6120ea2405bf4e4fe9c7/examples/models/gltf/ferrari.glb"
    "${source}" TLS_VERIFY ON
    EXPECTED_HASH SHA256=cafe3f48da6797aa9bde75ca768bc5b57db366575fd233e90df186ae988a876e)
# Decode the Draco stream offline for Gaze's native glTF reader.
execute_process(COMMAND "${NPX}" --yes --package=@gltf-transform/cli@4.5.1
    gltf-transform copy "${source}" "${decoded}" COMMAND_ERROR_IS_FATAL ANY)
configure_file("${decoded}" "${car}" COPYONLY)

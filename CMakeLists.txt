cmake_minimum_required(VERSION 3.20)
project(AiverseSimulation VERSION 0.3.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(AIVERSE_SIMULATION_WITH_PROCESS
       "Build the bridge to aiverse::lib::process, the JSON scenario format and aiverse-sim" ON)

# Classroom models: header-only, standard library only.
add_library(aiverse_simulation INTERFACE)
add_library(Aiverse::Simulation ALIAS aiverse_simulation)
target_compile_features(aiverse_simulation INTERFACE cxx_std_20)
target_include_directories(aiverse_simulation INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
set_target_properties(aiverse_simulation PROPERTIES EXPORT_NAME Simulation)

if(AIVERSE_SIMULATION_WITH_PROCESS)
    include(FetchContent)
    include(cmake/AiverseProcess.cmake)
    aiverse_simulation_resolve_process(AIVERSE_PROCESS_INCLUDE_DIR)

    # The engine solver, pinned by engine.lock.json. Never copied into this repository.
    add_library(aiverse_simulation_process INTERFACE)
    add_library(Aiverse::SimulationProcess ALIAS aiverse_simulation_process)
    target_link_libraries(aiverse_simulation_process INTERFACE aiverse_simulation)
    target_include_directories(aiverse_simulation_process SYSTEM INTERFACE
        "$<BUILD_INTERFACE:${AIVERSE_PROCESS_INCLUDE_DIR}>")

    find_package(nlohmann_json 3.11 QUIET)
    if(NOT nlohmann_json_FOUND)
        FetchContent_Declare(nlohmann_json
            URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
            URL_HASH SHA256=d6c65aca6b1ed68e7a182f4757257b107ae403032760ed6ef121c9d55e81757d
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(nlohmann_json)
    endif()

    # JSON scenario format (schema 1) on top of the engine solver.
    add_library(aiverse_simulation_scenario INTERFACE)
    add_library(Aiverse::SimulationScenario ALIAS aiverse_simulation_scenario)
    target_link_libraries(aiverse_simulation_scenario INTERFACE
        aiverse_simulation_process nlohmann_json::nlohmann_json)

    add_executable(aiverse_sim tools/aiverse_sim.cpp)
    set_target_properties(aiverse_sim PROPERTIES OUTPUT_NAME aiverse-sim)
    target_link_libraries(aiverse_sim PRIVATE aiverse_simulation_scenario)

    # WebAssembly for the Studio plugin (stages Q1-Q2): same headers, same solver, ES module output.
    # aiverse_sim_wasm: .mjs + .wasm for Node and pages; aiverse_sim_plugin_wasm: one self-contained .mjs
    # (wasm embedded) that studio/build.mjs bundles into the sandboxed plugin entry.
    if(EMSCRIPTEN)
        foreach(variant aiverse_sim_wasm aiverse_sim_plugin_wasm)
            add_executable(${variant} wasm/aiverse_sim_wasm.cpp)
            target_link_libraries(${variant} PRIVATE aiverse_simulation_scenario)
            target_compile_definitions(${variant} PRIVATE AIVERSE_SIMULATION_VERSION="${PROJECT_VERSION}")
            target_compile_options(${variant} PRIVATE -fwasm-exceptions)
            target_link_options(${variant} PRIVATE -fwasm-exceptions
                -sMODULARIZE=1 -sEXPORT_ES6=1 -sEXPORT_NAME=createAiverseSim
                -sALLOW_MEMORY_GROWTH=1 -sFILESYSTEM=0
                "-sEXPORTED_FUNCTIONS=[_aiverse_sim_run,_aiverse_sim_compare,_aiverse_sim_ok,_aiverse_sim_version]"
                "-sEXPORTED_RUNTIME_METHODS=[cwrap,ccall,UTF8ToString]")
            set_target_properties(${variant} PROPERTIES OUTPUT_NAME ${variant} SUFFIX ".mjs")
        endforeach()
        target_link_options(aiverse_sim_wasm PRIVATE -sENVIRONMENT=web,worker,node)
        target_link_options(aiverse_sim_plugin_wasm PRIVATE -sENVIRONMENT=web -sSINGLE_FILE=1)
    endif()
endif()

install(TARGETS aiverse_simulation EXPORT AiverseSimulationTargets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT AiverseSimulationTargets NAMESPACE Aiverse::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AiverseSimulation)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/AiverseSimulationConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion ARCH_INDEPENDENT)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/AiverseSimulationConfig.cmake"
     "include(\"\${CMAKE_CURRENT_LIST_DIR}/AiverseSimulationTargets.cmake\")\n")
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/AiverseSimulationConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/AiverseSimulationConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/AiverseSimulation)
if(AIVERSE_SIMULATION_WITH_PROCESS)
    install(TARGETS aiverse_sim RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    add_executable(campus_demo examples/campus.cpp)
    target_link_libraries(campus_demo PRIVATE Aiverse::Simulation)
    add_executable(aisle_demo examples/aisle_load.cpp)
    target_link_libraries(aisle_demo PRIVATE Aiverse::Simulation)
    add_executable(warehouse_demo examples/warehouse.cpp)
    target_link_libraries(warehouse_demo PRIVATE Aiverse::Simulation)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(campus_tests tests/campus.cpp)
        target_link_libraries(campus_tests PRIVATE Aiverse::Simulation)
        add_test(NAME campus_queue COMMAND campus_tests)
        add_executable(warehouse_tests tests/warehouse.cpp)
        target_link_libraries(warehouse_tests PRIVATE Aiverse::Simulation)
        add_test(NAME warehouse_queue COMMAND warehouse_tests)
        add_executable(aisle_tests tests/aisle_load.cpp)
        target_link_libraries(aisle_tests PRIVATE Aiverse::Simulation)
        add_test(NAME aisle_load COMMAND aisle_tests "${CMAKE_CURRENT_SOURCE_DIR}/examples/aisle_load.csv")
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            add_test(NAME plugin_manifest
                     COMMAND Python3::Interpreter "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_plugin_manifest.py")
        endif()
        if(AIVERSE_SIMULATION_WITH_PROCESS)
            add_executable(process_bridge_tests tests/process_bridge.cpp)
            target_link_libraries(process_bridge_tests PRIVATE Aiverse::SimulationProcess)
            add_test(NAME process_bridge COMMAND process_bridge_tests)
            add_executable(scenario_json_tests tests/scenario_json.cpp)
            target_link_libraries(scenario_json_tests PRIVATE Aiverse::SimulationScenario)
            add_test(NAME scenario_json COMMAND scenario_json_tests)
            add_test(NAME cli_run COMMAND aiverse_sim run
                     "${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios/help_desk.json")
            set_tests_properties(cli_run PROPERTIES
                PASS_REGULAR_EXPRESSION "\"meanObservedWaitMs\": 2,")
            add_test(NAME cli_compare COMMAND aiverse_sim compare
                     "${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios/baseline.json"
                     "${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios/extra_counter.json"
                     --repeats 20 --seed 7)
            set_tests_properties(cli_compare PROPERTIES PASS_REGULAR_EXPRESSION "\"meanWaitDeltaMs\": -")
            add_test(NAME cli_rejects_unknown_field COMMAND aiverse_sim run
                     "${CMAKE_CURRENT_SOURCE_DIR}/tests/data/unknown_field.json")
            set_tests_properties(cli_rejects_unknown_field PROPERTIES WILL_FAIL TRUE)
            if(AIVERSE_ROOT)
                add_executable(scenario_adapter_tests tests/scenario_adapters.cpp
                    "${AIVERSE_ROOT}/engine/data/Json.cpp" "${AIVERSE_ROOT}/engine/core/Fixed.cpp")
                target_include_directories(scenario_adapter_tests PRIVATE "${AIVERSE_ROOT}")
                target_link_libraries(scenario_adapter_tests PRIVATE Aiverse::SimulationScenario)
                add_test(NAME scenario_adapters COMMAND scenario_adapter_tests)
            endif()
        endif()
    endif()
endif()

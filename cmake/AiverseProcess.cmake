# Resolves the AIVERSE process-simulation library (aiverse::lib::process).
#
# The solver lives in the AIVERSE engine repository and is never copied here.
# With AIVERSE_ROOT pointing at a compatible checkout, its headers are used in
# place. Otherwise the header-only files pinned in engine.lock.json are
# downloaded once into the build tree and verified against their SHA-256.

set(AIVERSE_ROOT "" CACHE PATH "Optional AIVERSE checkout that provides libraries/include")

function(aiverse_simulation_resolve_engine out_root)
    set(lock_file "${PROJECT_SOURCE_DIR}/engine.lock.json")
    file(READ "${lock_file}" lock)
    string(JSON repository GET "${lock}" repository)
    string(JSON revision GET "${lock}" revision)
    string(JSON header_count LENGTH "${lock}" headers)
    math(EXPR last "${header_count} - 1")

    if(AIVERSE_ROOT)
        if(NOT EXISTS "${AIVERSE_ROOT}/engine/core/ECS.h")
            message(FATAL_ERROR "AIVERSE_ROOT must provide engine/core/ECS.h")
        endif()
        if(AIVERSE_SIMULATION_WITH_PROCESS AND NOT EXISTS "${AIVERSE_ROOT}/libraries/include/aiverselib/process/ProcessSimulation.h")
            message(FATAL_ERROR "AIVERSE_ROOT does not contain libraries/include/aiverselib/process")
        endif()
        message(STATUS "AIVERSE headers from AIVERSE_ROOT")
        set(${out_root} "${AIVERSE_ROOT}" PARENT_SCOPE)
        return()
    endif()

    string(REGEX REPLACE "^https://github.com/" "https://raw.githubusercontent.com/" raw_base "${repository}")
    set(root "${CMAKE_BINARY_DIR}/_aiverse/${revision}")
    foreach(i RANGE ${last})
        string(JSON path GET "${lock}" headers ${i} path)
        if(NOT AIVERSE_SIMULATION_WITH_PROCESS AND NOT path STREQUAL "engine/core/ECS.h")
            continue()
        endif()
        string(JSON sha GET "${lock}" headers ${i} sha256)
        set(target "${root}/${path}")
        if(EXISTS "${target}")
            file(SHA256 "${target}" actual)
            if(actual STREQUAL sha)
                continue()
            endif()
        endif()
        file(DOWNLOAD "${raw_base}/${revision}/${path}" "${target}"
             EXPECTED_HASH SHA256=${sha} STATUS status TLS_VERIFY ON)
        list(GET status 0 code)
        if(NOT code EQUAL 0)
            list(GET status 1 reason)
            message(FATAL_ERROR "Could not fetch ${path} at ${revision}: ${reason}. "
                                "Set AIVERSE_ROOT to an AIVERSE checkout to build offline.")
        endif()
    endforeach()
    message(STATUS "AIVERSE headers pinned at ${revision}")
    set(${out_root} "${root}" PARENT_SCOPE)
endfunction()

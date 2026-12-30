include_guard(GLOBAL)

function(set_up_build_types allowedBuildTypes)
    get_property(isMultiConfig GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
    if(isMultiConfig)
        # Set the possible choices for multi-config generators (like Visual
        # Studio Projects) that choose the build type at build time.
        set(CMAKE_CONFIGURATION_TYPES "${allowedBuildTypes}"
            CACHE STRING "Supported build types: ${allowedBuildTypes}" FORCE)
    else()
        # Set the possible choices for programs like ccmake.
        set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "${allowedBuildTypes}")
        if(NOT CMAKE_BUILD_TYPE)
            message(STATUS "Defaulting to release build.")
            set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
        elseif(NOT CMAKE_BUILD_TYPE IN_LIST allowedBuildTypes)
            message(FATAL_ERROR "Unknown build type: ${CMAKE_BUILD_TYPE}. "
                "Supported build types: ${allowedBuildTypes}")
        endif()
    endif()
endfunction()

# Turns the entries of HEADERS into include/<entry>.h and the entries of
# SOURCES into src/<entry>.cc. Every file must exist. If a file only exists
# with another extension, the error message says so.
function(resolve_library_files _LIBRARY_NAME _ENTRIES_VAR _DIR _EXTENSION)
    if (_EXTENSION STREQUAL ".h")
        set(_OTHER_EXTENSIONS .hpp .hh .hxx .h++)
    else()
        set(_OTHER_EXTENSIONS .cpp .cxx .c++)
    endif()
    set(_FILES)
    foreach(_ENTRY ${${_ENTRIES_VAR}})
        set(_STEM "${PROJECT_SOURCE_DIR}/${_DIR}/${_ENTRY}")
        set(_FILE "${_STEM}${_EXTENSION}")
        if (NOT EXISTS "${_FILE}")
            foreach(_OTHER_EXTENSION ${_OTHER_EXTENSIONS})
                if (EXISTS "${_STEM}${_OTHER_EXTENSION}")
                    message(FATAL_ERROR "create_library(${_LIBRARY_NAME}): "
                        "${_STEM}${_OTHER_EXTENSION} uses the extension "
                        "${_OTHER_EXTENSION}, but the project uses ${_EXTENSION}. "
                        "Please rename the file.")
                endif()
            endforeach()
            message(FATAL_ERROR "create_library(${_LIBRARY_NAME}): file not found: ${_FILE}")
        endif()
        list(APPEND _FILES "${_FILE}")
    endforeach()
    set(${_ENTRIES_VAR} ${_FILES} PARENT_SCOPE)
endfunction()

function(create_library)
    set(_ONE_VALUE_ARGS NAME HELP TARGET)
    set(_MULTI_VALUE_ARGS HEADERS SOURCES DEPENDS)
    cmake_parse_arguments(_LIBRARY "" "${_ONE_VALUE_ARGS}" "${_MULTI_VALUE_ARGS}" ${ARGN})
    # Check mandatory arguments.
    if(NOT _LIBRARY_NAME)
        message(FATAL_ERROR "create_library: 'NAME' argument required.")
    endif()

    resolve_library_files(${_LIBRARY_NAME} _LIBRARY_HEADERS include .h)
    resolve_library_files(${_LIBRARY_NAME} _LIBRARY_SOURCES src .cc)

    if (_LIBRARY_SOURCES)
        add_library(${_LIBRARY_NAME}_obj OBJECT ${_LIBRARY_HEADERS} ${_LIBRARY_SOURCES})
        set_target_properties(${_LIBRARY_NAME}_obj PROPERTIES FOLDER "ObjLibs")
        target_link_libraries(${_LIBRARY_NAME}_obj PUBLIC common_cxx_flags)
        if (USE_PRECOMPILED_HEADERS)
            target_precompile_headers(${_LIBRARY_NAME}_obj REUSE_FROM common_pch)
        endif()
        foreach(lib ${_LIBRARY_DEPENDS})
            target_link_libraries(${_LIBRARY_NAME}_obj PUBLIC ${lib})
        endforeach()

        add_library(${_LIBRARY_NAME} INTERFACE)
        target_link_libraries(${_LIBRARY_NAME} INTERFACE ${_LIBRARY_NAME}_obj
        $<TARGET_OBJECTS:${_LIBRARY_NAME}_obj>)
    else()
        add_library(${_LIBRARY_NAME} INTERFACE ${_LIBRARY_HEADERS})
        set_target_properties(${_LIBRARY_NAME} PROPERTIES FOLDER "IntLibs")
        target_link_libraries(${_LIBRARY_NAME} INTERFACE common_cxx_flags)

        foreach(lib ${_LIBRARY_DEPENDS})
            target_link_libraries(${_LIBRARY_NAME} INTERFACE ${lib})
        endforeach()
    endif()

    # Link with target
    if (_LIBRARY_TARGET)
        # Decide whether the library should be enabled by default.
        if (DISABLE_LIBRARIES_BY_DEFAULT)
            set(_OPTION_DEFAULT FALSE)
        else()
            set(_OPTION_DEFAULT TRUE)
        endif()

        # Add option to enable library
        string(TOUPPER ${_LIBRARY_NAME} _LIBRARY_NAME_UPPER)
        option(LIBRARY_${_LIBRARY_NAME_UPPER}_ENABLED ${_LIBRARY_HELP} ${_OPTION_DEFAULT})

        if (LIBRARY_${_LIBRARY_NAME_UPPER}_ENABLED)
            target_link_libraries(${_LIBRARY_TARGET} PUBLIC ${_LIBRARY_NAME})
        endif()
    endif()
endfunction()

function(copy_runtime_dlls_post_build _TARGET_NAME)
    add_custom_command(TARGET ${_TARGET_NAME} POST_BUILD
        COMMAND
        "${CMAKE_COMMAND}" -E copy -t "$<TARGET_FILE_DIR:${_TARGET_NAME}>"
        "$<TARGET_RUNTIME_DLLS:${_TARGET_NAME}>"
        COMMAND_EXPAND_LISTS
    )
endfunction()

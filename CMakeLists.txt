# Two configurations types are defined:
#
# * release (default)
#      -O3 optimisation, no debugging symbols, assertions inactive
# * debug
#      no optimisation, full debugging information, assertions active

cmake_minimum_required(VERSION 3.27)

project(probfd
    DESCRIPTION "Probabilistic Fast Downward is an extension of the \
                 domain-independent classical planning system Fast Downward \
                 for probabilistic planning."
    LANGUAGES CXX)

# Path containing custom CMake modules
list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

# If the Doxyfile exists, add a custom target to build the documentation.
if (EXISTS ${PROJECT_SOURCE_DIR}/docs/Doxyfile)
    # check if Doxygen is installed
    message(CHECK_START "Looking for Doxygen")

    find_package(Doxygen)
    if (DOXYGEN_FOUND)
        get_target_property(doxygen_dir Doxygen::doxygen IMPORTED_LOCATION)
        message(CHECK_PASS "found : ${doxygen_dir} (version ${DOXYGEN_VERSION})")
        message(VERBOSE "Adding documentation target.")

        doxygen_add_docs(docs
            CONFIG_FILE ${PROJECT_SOURCE_DIR}/docs/Doxyfile
            WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}/docs)
    else ()
        message(CHECK_FAIL "not found")
        message(VERBOSE "Documentation target not added because doxygen is not installed.")
    endif ()
else ()
    message(VERBOSE "Documentation target not added because Doxyfile is missing.")
endif ()

# The unit tests are added in src/tests. enable_testing() has to be called in
# the top-level directory so that ctest finds the tests in the build root.
option(BUILD_TESTS "Enables the unit tests." OFF)
if (BUILD_TESTS)
    enable_testing()
endif ()

# Add search component as a subproject.
add_subdirectory(src)

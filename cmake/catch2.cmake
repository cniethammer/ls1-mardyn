# Catch2 based unit tests, built as separate programs and run with ctest
if(ENABLE_UNIT_TESTS)
    find_package(Catch2 3 QUIET)
    if(Catch2_FOUND)
        message(STATUS "Catch2 found")
        include(Catch)
    else()
        message(STATUS "Catch2 not found: Catch2 based unit tests will not be built")
    endif()
endif()

# mardyn_add_catch2_test(<name>
#     SOURCES     <file>...
#     [LIBRARIES   <library>...]
#     [TEST_PREFIX <prefix>]
#     )
#
# Adds the test program <name> and registers its test cases with ctest. <name> is also the name of
# the CMake target, e.g. for target_link_libraries(). Does nothing if Catch2 was not found, so check
# with if(TARGET <name>) before using the target.
#   SOURCES      source files of the test and all source files of MarDyn it needs, except for the
#                logger: it is always added and Log::global_log is set up for the whole test run
#   LIBRARIES    additional libraries the test links against, e.g. mardyn_xml for reading XML
#   TEST_PREFIX  prefix of the ctest names of the test cases (default: <name> without the suffix
#                "Test", followed by a dot, e.g. "Site." for SiteTest)
#
# The programs do not link against mardyn_settings, so they are built without MPI, OpenMP and ADIOS2.
# Options set as global compiler flags, e.g. the precision, do apply.
# Tests using MPI need "LIBRARIES mardyn_settings" and a main() that calls MPI_Init() and
# MPI_Finalize() instead of the one from Catch2::Catch2WithMain.
function(mardyn_add_catch2_test NAME)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "TEST_PREFIX" "SOURCES;LIBRARIES")
    if(ARG_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "mardyn_add_catch2_test(${NAME}): unknown arguments: ${ARG_UNPARSED_ARGUMENTS}")
    endif()
    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "mardyn_add_catch2_test(${NAME}): SOURCES is required")
    endif()
    if(NOT DEFINED ARG_TEST_PREFIX)
        string(REGEX REPLACE "Test$" "" ARG_TEST_PREFIX "${NAME}")
        string(APPEND ARG_TEST_PREFIX ".")
    endif()

    if(NOT Catch2_FOUND)
        return()
    endif()

    # The listener registers itself, so it has to be a source file of the test: the linker would
    # drop it from a static library.
    add_executable(${NAME}
        ${ARG_SOURCES}
        ${PROJECT_SOURCE_DIR}/src/utils/Logger.cpp
        ${PROJECT_SOURCE_DIR}/src/utils/tests/GlobalLogListener.cpp
        )
    target_include_directories(${NAME} PRIVATE ${PROJECT_SOURCE_DIR}/src)
    target_link_libraries(${NAME} PRIVATE Catch2::Catch2WithMain ${ARG_LIBRARIES})

    catch_discover_tests(${NAME} TEST_PREFIX "${ARG_TEST_PREFIX}")
endfunction()

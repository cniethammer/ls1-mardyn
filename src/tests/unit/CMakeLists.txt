# With MAMICO_COUPLING, MarDyn is built as a library, so there is no executable to run.
if(NOT MAMICO_COUPLING)
add_test(
        NAME MarDyn_test
        COMMAND MarDyn -t -d ${PROJECT_SOURCE_DIR}/test_input
)
endif()

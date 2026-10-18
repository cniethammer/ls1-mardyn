# The option ENABLE_UNIT_TESTS is declared in cmake/cppunit.cmake (default: OFF),
# which is included in the top-level CMakeLists.txt before this directory is added.
if(ENABLE_UNIT_TESTS)
    add_subdirectory(unit)
endif()

option(ENABLE_INTEGRATION_TESTS "Build integration tests" ON)
if(ENABLE_INTEGRATION_TESTS)
    add_subdirectory(integration)
endif()

target_sources(MarDyn
    PRIVATE
        CommonTest.cpp
        MarDynInitOptionsTest.cpp
    )


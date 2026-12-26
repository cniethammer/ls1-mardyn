target_sources(MarDyn
    PRIVATE
        Coordinate3D.cpp
        Expression.cpp
        FileUtils.cpp
        Logger.cpp
        Math.cpp
        MPI_Info_object.cpp
        nnls.cpp
        OptionParser.cpp
        PrintThreadPinningToCPU.cpp
        Random.cpp
        Region.cpp
        SteereoIntegration.cpp
        SysMon.cpp
        Testing.cpp
        TestWithSimulationSetup.cpp
        Timer.cpp
    )

# Reading of XML files. An interface library, i.e. MarDyn and each test linking it compile the sources with
# their own settings, because the class XMLfile differs between builds with and without MPI.
# Do not link it to plugins: they are part of MarDyn, which already contains this code.
add_library(mardyn_xml INTERFACE)
target_sources(mardyn_xml INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/xmlfile.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/xmlfileUnits.cpp
    )
target_link_libraries(mardyn_xml INTERFACE rapidxml)
target_link_libraries(MarDyn PRIVATE mardyn_xml)

if(ENABLE_UNIT_TESTS)
    add_subdirectory(tests)
endif(ENABLE_UNIT_TESTS)


add_subdirectory(generator)


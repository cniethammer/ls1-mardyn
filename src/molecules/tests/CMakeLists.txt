mardyn_add_catch2_test(ComponentTest
    SOURCES
        ComponentTest.cpp
        ${PROJECT_SOURCE_DIR}/src/molecules/Component.cpp
    LIBRARIES
        mardyn_xml
    )

mardyn_add_catch2_test(QuaternionTest
    SOURCES
        QuaternionTest.cpp
        ${PROJECT_SOURCE_DIR}/src/molecules/Quaternion.cpp
    )

mardyn_add_catch2_test(SiteTest
    SOURCES
        SiteTest.cpp
    LIBRARIES
        mardyn_xml
    )

target_sources(MarDyn
    PRIVATE
        AlignedArrayTest.cpp
        AlignedArrayTripletTest.cpp
        ConcatenatedAlignedArrayRMMTest.cpp
        FixedSizeQueueTest.cpp
        PermutationTest.cpp
        RandomTest.cpp
        UnorderedVectorTest.cpp
    )

mardyn_add_catch2_test(StringUtilsTest
    SOURCES StringUtilsTest.cpp
    )

mardyn_add_catch2_test(MathTest
    SOURCES MathTest.cpp ../Math.cpp
    )

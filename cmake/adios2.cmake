option(ENABLE_ADIOS2 "Enables the ADIOS2 writer type." ON)

if (ENABLE_ADIOS2)
    # The ADIOS2 reader needs molecule data that is not available in the reduced memory mode.
    if(REDUCED_MEMORY_MODE)
        message(FATAL_ERROR "REDUCED_MEMORY_MODE does not support ADIOS2. Disable ADIOS2 with -DENABLE_ADIOS2=OFF.")
    endif()

    # 2.7.1.436 is the version ls1 used for a long time (formerly fetched via
    # FetchContent); upstream fetched v2.12.1 for C++20 compatibility when
    # building ADIOS2 as part of ls1.
    #
    # Debian/Ubuntu install the CMake config of the MPI and the serial variant in separate
    # subdirectories, which find_package() does not search by default.
    if(ENABLE_MPI)
        set(adios2_variant mpi)
    else()
        set(adios2_variant serial)
    endif()
    find_package(ADIOS2 2.7.1.436 REQUIRED PATH_SUFFIXES ${adios2_variant})

    if(NOT DEFINED ADIOS2_HAVE_MPI)
        set(ADIOS2_HAVE_MPI OFF)
    endif()
    if(ADIOS2_HAVE_MPI AND NOT ENABLE_MPI)
        message(WARNING "ADIOS2 was built with MPI but ENABLE_MPI is OFF. Either enable MPI (-DENABLE_MPI=ON) or use an ADIOS2 build without MPI.")
    elseif(ENABLE_MPI AND NOT ADIOS2_HAVE_MPI)
        message(FATAL_ERROR "ENABLE_MPI is ON but ADIOS2 was built without MPI")
    endif()
    message(STATUS "Using ADIOS2.")
else ()
    message(STATUS "Not using ADIOS2.")
endif ()

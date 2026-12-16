cmake_minimum_required(VERSION 3.16)
project(pvlib_cpp VERSION 0.16.1.1 LANGUAGES CXX)
if(MSVC)
    add_compile_options(/utf-8)
endif()

if(NOT TARGET nlohmann_json::nlohmann_json)
    find_package(nlohmann_json 3.11 CONFIG REQUIRED)
endif()
if(NOT TARGET Eigen3::Eigen)
    find_package(Eigen3 CONFIG REQUIRED)
endif()
find_path(BOOST_MATH_INCLUDE_DIR boost/math/special_functions/lambert_w.hpp)
if(NOT BOOST_MATH_INCLUDE_DIR)
    message(FATAL_ERROR "Install Boost.Math or set BOOST_MATH_INCLUDE_DIR to its include directory")
endif()

add_library(pvlib_cpp STATIC
    src/acis.cpp
    src/adr.cpp
    src/archive.cpp
    src/arrays.cpp
    src/astronomy.cpp
    src/atmosphere.cpp
    src/bands.cpp
    src/calibration.cpp
    src/clearsky.cpp
    src/commercial.cpp
    src/components.cpp
    src/dates.cpp
    src/detection.cpp
    src/diode.cpp
    src/endpoints.cpp
    src/factors.cpp
    src/iam.cpp
    src/inverter.cpp
    src/ivtools.cpp
    src/json.cpp
    src/lambert.cpp
    src/linke.cpp
    src/location.cpp
    src/location_weather.cpp
    src/losses.cpp
    src/modelchain.cpp
    src/modules.cpp
    src/multifit.cpp
    src/networks.cpp
    src/photons.cpp
    src/pipeline.cpp
    src/providers.cpp
    src/pvgis.cpp
    src/pvlib.cpp
    src/radiation.cpp
    src/reanalysis.cpp
    src/roots.cpp
    src/scaling.cpp
    src/sky.cpp
    src/solarposition.cpp
    src/spa.cpp
    src/spec.cpp
    src/spectrum.cpp
    src/split.cpp
    src/stations.cpp
    src/systems.cpp
    src/thermal.cpp
    src/tracking.cpp
    src/transient.cpp
    src/view.cpp
    src/weather.cpp
)
add_library(pvlib::pvlib ALIAS pvlib_cpp)
target_include_directories(pvlib_cpp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(pvlib_cpp PUBLIC cxx_std_20)
target_include_directories(pvlib_cpp SYSTEM PRIVATE "${BOOST_MATH_INCLUDE_DIR}")
target_compile_definitions(pvlib_cpp PRIVATE BOOST_MATH_STANDALONE)
target_link_libraries(pvlib_cpp PRIVATE Eigen3::Eigen nlohmann_json::nlohmann_json)

set(PVLIB_SSC_LIBRARY "" CACHE FILEPATH "Optional double precision SSC library for CEC fitting")
if(PVLIB_SSC_LIBRARY)
    add_library(pvlib_cec STATIC src/cec.cpp)
    add_library(pvlib::cec ALIAS pvlib_cec)
    target_link_libraries(pvlib_cec PUBLIC pvlib::pvlib PRIVATE "${PVLIB_SSC_LIBRARY}")
endif()

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    add_executable(pvlib_example examples/chain.cpp)
    target_link_libraries(pvlib_example PRIVATE pvlib::pvlib)
    add_executable(spa_example examples/solarposition.cpp)
    target_link_libraries(spa_example PRIVATE pvlib::pvlib)
    add_executable(modelchain_example examples/modelchain.cpp)
    target_link_libraries(modelchain_example PRIVATE pvlib::pvlib)
    include(CTest)
    if(BUILD_TESTING)
        function(pvlib_scalar_test name)
            add_executable(${name}_parity tests/${name}.cpp)
            target_link_libraries(${name}_parity PRIVATE pvlib::pvlib)
            add_test(NAME ${name}_parity COMMAND ${name}_parity)
        endfunction()
        add_test(NAME modelchain_example COMMAND modelchain_example)
        pvlib_scalar_test(negative)
        pvlib_scalar_test(degree)
        pvlib_scalar_test(atmosphere)
        pvlib_scalar_test(analytical)
        pvlib_scalar_test(spa_math)
        pvlib_scalar_test(events)
        pvlib_scalar_test(sky)
        pvlib_scalar_test(split)
        pvlib_scalar_test(perez)
        pvlib_scalar_test(inverse)
        pvlib_scalar_test(extra)
        pvlib_scalar_test(iam)
        pvlib_scalar_test(optics)
        pvlib_scalar_test(calibration)
        pvlib_scalar_test(thermal)
        pvlib_scalar_test(modules)
        pvlib_scalar_test(transient)
        pvlib_scalar_test(adr)
        pvlib_scalar_test(ac)
        pvlib_scalar_test(clear)
        pvlib_scalar_test(linke)
        pvlib_scalar_test(detection)
        pvlib_scalar_test(diode)
        pvlib_scalar_test(roots)
        pvlib_scalar_test(curves)
        pvlib_scalar_test(spec)
        if(PVLIB_SSC_LIBRARY)
            pvlib_scalar_test(cec)
            target_link_libraries(cec_parity PRIVATE pvlib::cec)
        endif()
        pvlib_scalar_test(iec)
        pvlib_scalar_test(multifit)
        pvlib_scalar_test(geometry)
        pvlib_scalar_test(view)
        pvlib_scalar_test(sheds)
        pvlib_scalar_test(factors)
        pvlib_scalar_test(modifiers)
        pvlib_scalar_test(photons)
        pvlib_scalar_test(bands)
        pvlib_scalar_test(losses)
        pvlib_scalar_test(scaling)
        pvlib_scalar_test(components)
        pvlib_scalar_test(weather)
        pvlib_scalar_test(stations)
        pvlib_scalar_test(networks)
        pvlib_scalar_test(radiation)
        pvlib_scalar_test(pvgis)
        pvlib_scalar_test(mapping)
        pvlib_scalar_test(dates)
        pvlib_scalar_test(sites)
        pvlib_scalar_test(arrays)
        pvlib_scalar_test(systems)
        pvlib_scalar_test(selection)
        pvlib_scalar_test(pipeline)
        pvlib_scalar_test(recovery)
        pvlib_scalar_test(requests_data)
        pvlib_scalar_test(endpoints)
        pvlib_scalar_test(archive)
        pvlib_scalar_test(acis)
        pvlib_scalar_test(commercial)
        pvlib_scalar_test(reanalysis)
        pvlib_scalar_test(astronomy)
        pvlib_scalar_test(batch)
        pvlib_scalar_test(stages)
        pvlib_scalar_test(upstream)
        pvlib_scalar_test(remaining)
        add_executable(original_series tests/original_series.cpp)
        target_link_libraries(original_series PRIVATE pvlib::pvlib)
        add_executable(original_files tests/original_files.cpp)
        target_link_libraries(original_files PRIVATE pvlib::pvlib)
        add_test(NAME upstream_wrong_reference COMMAND upstream_parity --wrong)
        set_tests_properties(upstream_wrong_reference PROPERTIES WILL_FAIL TRUE)
        add_executable(parity tests/parity.cpp)
        target_link_libraries(parity PRIVATE pvlib::pvlib)
        add_test(NAME parity COMMAND parity)
        add_test(NAME wrong_reference COMMAND parity --wrong)
        set_tests_properties(wrong_reference PROPERTIES WILL_FAIL TRUE)
        add_test(NAME example COMMAND pvlib_example)

        add_executable(spa_parity tests/spa_parity.cpp)
        target_link_libraries(spa_parity PRIVATE pvlib::pvlib)
        add_test(NAME spa_parity COMMAND spa_parity)
        add_test(NAME spa_wrong_reference COMMAND spa_parity --wrong)
        set_tests_properties(spa_wrong_reference PROPERTIES WILL_FAIL TRUE)
        add_test(NAME spa_example COMMAND spa_example)

        add_executable(utc_dc_parity tests/utc_dc.cpp)
        target_link_libraries(utc_dc_parity PRIVATE pvlib::pvlib)
        add_test(NAME utc_dc_parity COMMAND utc_dc_parity)
        add_test(NAME utc_dc_wrong_reference COMMAND utc_dc_parity --wrong)
        set_tests_properties(utc_dc_wrong_reference PROPERTIES WILL_FAIL TRUE)
    endif()
endif()

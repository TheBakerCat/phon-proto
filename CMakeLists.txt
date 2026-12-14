cmake_minimum_required(VERSION 3.16)

project(phon-proto
    VERSION 0.1.2
    DESCRIPTION "Single source of truth for the Phon BLE GATT, Smart ANC, Dual-Bank OTA, Crash Dump, and BLE Beacon wire protocol"
    LANGUAGES C CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(PHON_PROTO_BUILD_TESTS "Build phon-proto C11 and C++20 verification tests" ON)
option(PHON_PROTO_INSTALL "Generate install targets for phon-proto" ON)

add_library(phon_proto INTERFACE)
add_library(phon::proto ALIAS phon_proto)

target_include_directories(phon_proto
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(phon_proto INTERFACE c_std_11)

if(PHON_PROTO_BUILD_TESTS)
    enable_testing()

    add_executable(test_proto_c11 tests/test_proto_c11.c)
    target_link_libraries(test_proto_c11 PRIVATE phon::proto)
    set_target_properties(test_proto_c11 PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_proto_c11 PRIVATE /W4 /WX)
    else()
        target_compile_options(test_proto_c11 PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME proto_c11 COMMAND test_proto_c11)

    add_executable(test_proto_cpp20 tests/test_proto_cpp20.cpp)
    target_link_libraries(test_proto_cpp20 PRIVATE phon::proto)
    set_target_properties(test_proto_cpp20 PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(test_proto_cpp20 PRIVATE /W4 /WX)
    else()
        target_compile_options(test_proto_cpp20 PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
    add_test(NAME proto_cpp20 COMMAND test_proto_cpp20)
endif()

if(PHON_PROTO_INSTALL)
    install(
        TARGETS phon_proto
        EXPORT phon-protoTargets
    )

    install(
        DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(
        EXPORT phon-protoTargets
        FILE phon-protoTargets.cmake
        NAMESPACE phon::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/phon-proto
    )

    configure_package_config_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/phon-protoConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/phon-protoConfig.cmake
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/phon-proto
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/phon-protoConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(
        FILES
            ${CMAKE_CURRENT_BINARY_DIR}/phon-protoConfig.cmake
            ${CMAKE_CURRENT_BINARY_DIR}/phon-protoConfigVersion.cmake
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/phon-proto
    )
endif()

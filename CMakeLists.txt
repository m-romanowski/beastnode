cmake_minimum_required(VERSION 3.24)

project(beastnode VERSION 0.1.0 LANGUAGES CXX)

option(BEASTNODE_ENABLE_SSL "Enable SSL/TLS support in beastnode" OFF)
option(BEASTNODE_BUILD_SAMPLES "Build native sample targets" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(BEASTNODE_BOOST_VERSION 1.87.0)
string(
    CONCAT
    BEASTNODE_BOOST_ARCHIVE_URL
    "https://github.com/boostorg/boost/releases/download/boost-"
    "${BEASTNODE_BOOST_VERSION}/boost-${BEASTNODE_BOOST_VERSION}-cmake.tar.xz"
)
set(
    BEASTNODE_BOOST_SOURCE_DIR
    ""
    CACHE PATH "Use an existing Boost source tree instead of downloading one"
)
set(BOOST_INCLUDE_LIBRARIES
    asio
    beast
    multiprecision
    optional
    signals2
    smart_ptr
    system
)
set(
    BEASTNODE_CMAKE_FILES
    "${CMAKE_SOURCE_DIR}/CMakeLists.txt"
    "${CMAKE_SOURCE_DIR}/cmake/beastnodeConfig.cmake.in"
    "${CMAKE_SOURCE_DIR}/tests/package-consumer/CMakeLists.txt"
)

include(CMakePackageConfigHelpers)
include(CTest)
include(FetchContent)
include(GNUInstallDirs)
set(
    BEASTNODE_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/beastnode"
    CACHE STRING "Install path for beastnode CMake package files"
)
find_program(BEASTNODE_CMAKELINT_EXECUTABLE NAMES cmakelint)
find_program(BEASTNODE_CMAKE_FORMAT_EXECUTABLE NAMES cmake-format)

if(
    NOT BEASTNODE_BOOST_SOURCE_DIR
    AND EXISTS "${CMAKE_SOURCE_DIR}/build/_deps/boost-src/CMakeLists.txt"
)
    set(BEASTNODE_BOOST_SOURCE_DIR "${CMAKE_SOURCE_DIR}/build/_deps/boost-src")
endif()

if(BEASTNODE_BOOST_SOURCE_DIR)
    set(FETCHCONTENT_SOURCE_DIR_BOOST "${BEASTNODE_BOOST_SOURCE_DIR}")
endif()

if(BEASTNODE_CMAKELINT_EXECUTABLE)
    add_custom_target(
        lint-cmake
        COMMAND
            "${BEASTNODE_CMAKELINT_EXECUTABLE}"
            --config
            "${CMAKE_SOURCE_DIR}/.cmakelintrc"
            ${BEASTNODE_CMAKE_FILES}
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        COMMENT "Running cmakelint on repository CMake files"
        VERBATIM
    )
else()
    add_custom_target(
        lint-cmake
        COMMAND
            "${CMAKE_COMMAND}" -E echo
            "cmakelint not found. Install cmakelint to run the "
            "lint-cmake target."
        COMMAND "${CMAKE_COMMAND}" -E false
        COMMENT "cmakelint is required for the lint-cmake target"
        VERBATIM
    )
endif()

if(BEASTNODE_CMAKE_FORMAT_EXECUTABLE)
    add_custom_target(
        format-cmake
        COMMAND
            "${BEASTNODE_CMAKE_FORMAT_EXECUTABLE}"
            --config-files
            "${CMAKE_SOURCE_DIR}/.cmake-format.py"
            --in-place
            ${BEASTNODE_CMAKE_FILES}
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        COMMENT "Formatting repository CMake files with cmake-format"
        VERBATIM
    )
else()
    add_custom_target(
        format-cmake
        COMMAND
            "${CMAKE_COMMAND}" -E echo
            "cmake-format not found. Install cmake-format to run the "
            "format-cmake target."
        COMMAND "${CMAKE_COMMAND}" -E false
        COMMENT "cmake-format is required for the format-cmake target"
        VERBATIM
    )
endif()

fetchcontent_declare(
    boost
    URL "${BEASTNODE_BOOST_ARCHIVE_URL}"
    DOWNLOAD_EXTRACT_TIMESTAMP ON
)
fetchcontent_makeavailable(boost)

add_library(beastnode STATIC
    src/main/client/beastnodehttpclient.cpp
    src/main/client/beastnodewebsocketclient.cpp
)
add_library(beastnode::beastnode ALIAS beastnode)

target_compile_features(beastnode PUBLIC cxx_std_17)
target_include_directories(beastnode
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/src>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

find_package(Threads REQUIRED)
target_link_libraries(beastnode
    PUBLIC
        $<BUILD_INTERFACE:Boost::asio>
        $<BUILD_INTERFACE:Boost::beast>
        $<BUILD_INTERFACE:Boost::multiprecision>
        $<BUILD_INTERFACE:Boost::optional>
        $<BUILD_INTERFACE:Boost::signals2>
        $<BUILD_INTERFACE:Boost::smart_ptr>
        $<BUILD_INTERFACE:Boost::system>
        $<BUILD_INTERFACE:Threads::Threads>
)

if(BEASTNODE_ENABLE_SSL)
    target_compile_definitions(beastnode PUBLIC BEASTNODE_ENABLE_SSL=1)
    find_package(OpenSSL REQUIRED)
    target_link_libraries(
        beastnode
        PUBLIC
            $<BUILD_INTERFACE:OpenSSL::SSL>
            $<BUILD_INTERFACE:OpenSSL::Crypto>
    )
else()
    target_compile_definitions(beastnode PUBLIC BEASTNODE_ENABLE_SSL=0)
endif()

if(BEASTNODE_BUILD_SAMPLES)
    add_executable(beastnode_sample_server samples/server/main.cpp)
    target_compile_features(beastnode_sample_server PRIVATE cxx_std_17)
    target_link_libraries(beastnode_sample_server PRIVATE beastnode::beastnode)

    add_executable(beastnode_sample_client_http samples/client-http/main.cpp)
    target_compile_features(beastnode_sample_client_http PRIVATE cxx_std_17)
    target_link_libraries(
        beastnode_sample_client_http
        PRIVATE beastnode::beastnode
    )

    add_executable(
        beastnode_sample_client_websocket
        samples/client-websocket/main.cpp
    )
    target_compile_features(
        beastnode_sample_client_websocket
        PRIVATE cxx_std_17
    )
    target_link_libraries(
        beastnode_sample_client_websocket
        PRIVATE beastnode::beastnode
    )

    if(BEASTNODE_ENABLE_SSL)
        add_executable(
            beastnode_sample_server_ssl
            samples/server-ssl/main.cpp
        )
        target_compile_features(beastnode_sample_server_ssl PRIVATE cxx_std_17)
        target_link_libraries(
            beastnode_sample_server_ssl
            PRIVATE beastnode::beastnode
        )

        add_executable(beastnode_sample_client_ssl samples/client-ssl/main.cpp)
        target_compile_features(beastnode_sample_client_ssl PRIVATE cxx_std_17)
        target_link_libraries(
            beastnode_sample_client_ssl
            PRIVATE beastnode::beastnode
        )
    endif()
endif()

if(BUILD_TESTING)
    add_executable(beastnode_httpresponse_test tests/httpresponse_test.cpp)
    target_compile_features(beastnode_httpresponse_test PRIVATE cxx_std_17)
    target_link_libraries(
        beastnode_httpresponse_test
        PRIVATE beastnode::beastnode
    )
    add_test(
        NAME beastnode_httpresponse_test
        COMMAND beastnode_httpresponse_test
    )

    add_executable(beastnode_server_e2e_test tests/server_e2e_test.cpp)
    target_compile_features(beastnode_server_e2e_test PRIVATE cxx_std_17)
    target_link_libraries(
        beastnode_server_e2e_test
        PRIVATE beastnode::beastnode
    )
    add_test(
        NAME beastnode_server_e2e_test
        COMMAND beastnode_server_e2e_test
    )

    add_executable(beastnode_http_client_test tests/http_client_test.cpp)
    target_compile_features(beastnode_http_client_test PRIVATE cxx_std_17)
    target_link_libraries(
        beastnode_http_client_test
        PRIVATE beastnode::beastnode
    )
    add_test(
        NAME beastnode_http_client_test
        COMMAND beastnode_http_client_test
    )

    add_executable(
        beastnode_websocket_client_test
        tests/websocket_client_test.cpp
    )
    target_compile_features(beastnode_websocket_client_test PRIVATE cxx_std_17)
    target_link_libraries(
        beastnode_websocket_client_test
        PRIVATE beastnode::beastnode
    )
    add_test(
        NAME beastnode_websocket_client_test
        COMMAND beastnode_websocket_client_test
    )

    if(BEASTNODE_ENABLE_SSL)
        add_executable(beastnode_client_ssl_test tests/client_ssl_test.cpp)
        target_compile_features(beastnode_client_ssl_test PRIVATE cxx_std_17)
        target_link_libraries(
            beastnode_client_ssl_test
            PRIVATE beastnode::beastnode
        )
        add_test(
            NAME beastnode_client_ssl_test
            COMMAND beastnode_client_ssl_test
        )

        add_executable(
            beastnode_ssl_sample_server_test
            tests/ssl_sample_server_test.cpp
        )
        target_compile_features(
            beastnode_ssl_sample_server_test
            PRIVATE cxx_std_17
        )
        target_link_libraries(
            beastnode_ssl_sample_server_test
            PRIVATE beastnode::beastnode
        )
        add_test(
            NAME beastnode_ssl_sample_server_test
            COMMAND beastnode_ssl_sample_server_test
        )
    endif()
endif()

install(
    TARGETS beastnode
    EXPORT beastnodeTargets
)

install(
    DIRECTORY src/
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/src"
    PATTERN ".DS_Store" EXCLUDE
)

install(
    DIRECTORY lib/
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/lib"
    PATTERN ".DS_Store" EXCLUDE
)

file(GLOB BEASTNODE_BOOST_HEADER_DIRS
    "${boost_SOURCE_DIR}/libs/*/include/boost"
    "${boost_SOURCE_DIR}/libs/*/*/include/boost"
    "${boost_SOURCE_DIR}/libs/*/*/*/include/boost"
)

foreach(boost_header_dir IN LISTS BEASTNODE_BOOST_HEADER_DIRS)
    install(
        DIRECTORY "${boost_header_dir}/"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/boost"
        PATTERN ".DS_Store" EXCLUDE
    )
endforeach()

install(
    EXPORT beastnodeTargets
    FILE beastnodeTargets.cmake
    NAMESPACE beastnode::
    DESTINATION "${BEASTNODE_INSTALL_CMAKEDIR}"
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/beastnodeConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/beastnodeConfig.cmake"
    INSTALL_DESTINATION "${BEASTNODE_INSTALL_CMAKEDIR}"
    NO_SET_AND_CHECK_MACRO
    NO_CHECK_REQUIRED_COMPONENTS_MACRO
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/beastnodeConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/beastnodeConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/beastnodeConfigVersion.cmake"
    DESTINATION "${BEASTNODE_INSTALL_CMAKEDIR}"
)

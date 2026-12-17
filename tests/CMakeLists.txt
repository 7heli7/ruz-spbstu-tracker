include(GoogleTest)

function(add_gtest TARGET SRC)
    add_executable(${TARGET} ${SRC})
    target_link_libraries(${TARGET} PRIVATE
        project_options
        common_lib
        $<$<BOOL:${RUZ_TRACKER_BUILD_SERVER}>:server_lib>
        $<$<BOOL:${RUZ_TRACKER_BUILD_CLIENT}>:client_lib>
        GTest::gtest_main
    )
    # A hanging test must fail after a minute instead of blocking ctest for 25 minutes.
    gtest_discover_tests(${TARGET} PROPERTIES TIMEOUT 60)
endfunction()

set(COMMON_TEST_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/common/test_dto.cpp
)

if(RUZ_TRACKER_BUILD_CLIENT)
    set(CLIENT_TEST_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_config.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_file_token_storage.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_http_api_client.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_async_api_client.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/client/test_controller.cpp
    )
endif()

if(RUZ_TRACKER_BUILD_SERVER)
    set(SERVER_TEST_SOURCES
        # ...
    )
endif()

foreach(TEST_FILE ${COMMON_TEST_SOURCES} ${CLIENT_TEST_SOURCES} ${SERVER_TEST_SOURCES})
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    get_filename_component(TEST_DIR ${TEST_FILE} DIRECTORY)
    get_filename_component(TEST_GROUP ${TEST_DIR} NAME)
    # client/test_config.cpp -> target "client_test_config": tests/server may reuse file names
    add_gtest(${TEST_GROUP}_${TEST_NAME} ${TEST_FILE})
endforeach()

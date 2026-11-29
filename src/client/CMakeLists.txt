add_library(client_lib STATIC
    client_keep.cpp
)

target_link_libraries(client_lib PUBLIC
    project_options
    common_lib
    httplib::httplib
    nlohmann_json::nlohmann_json
    ftxui::screen
    ftxui::dom
    ftxui::component
)

target_compile_features(client_lib PUBLIC
    cxx_std_20
)

target_include_directories(client_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(client
    main.cpp
)

target_link_libraries(client PRIVATE
    client_lib
)

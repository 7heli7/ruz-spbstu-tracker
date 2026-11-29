add_library(common_lib STATIC
    common_keep.cpp
)

target_include_directories(common_lib
    PUBLIC $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/src>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(common_lib PUBLIC cxx_std_20)

target_link_libraries(common_lib PUBLIC
  project_options
  nlohmann_json::nlohmann_json
)

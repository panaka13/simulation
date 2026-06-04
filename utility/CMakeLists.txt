include_directories(
    include
)

add_library(
    utility_interface INTERFACE
)
target_link_libraries(
    utility_interface
    INTERFACE
        yaml-cpp::yaml-cpp
)

add_library(
    utility_impl
    src/random.cpp
    src/yaml.cpp
)
target_link_libraries(
    utility_impl
    PRIVATE
        yaml-cpp::yaml-cpp
)

add_library(
    utility_test
    src/random.cpp
    src/yaml.cpp
)
target_link_libraries(
    utility_test
    PRIVATE
        yaml-cpp::yaml-cpp
)
target_compile_definitions(
    utility_test PRIVATE UNIT_TEST
)
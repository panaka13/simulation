include_directories(
    include
)

add_library(
    utility_interface INTERFACE
)

add_library(
    utility_impl
    src/random.cpp
    src/yaml.cpp
)

add_library(
    utility_test
    src/random.cpp
    src/yaml.cpp
)
target_compile_definitions(
    utility_test PRIVATE UNIT_TEST
)
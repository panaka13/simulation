include_directories(
    include
    ${CMAKE_SOURCE_DIR}/utility/include
)

add_library(
    bdo_enhance
    src/marketplace.cpp
    src/enhance_target.cpp
    src/simulation.cpp
)
target_link_libraries(
    bdo_enhance
    PRIVATE
        yaml-cpp::yaml-cpp
    PUBLIC
        utility_interface
)

add_executable(
    bdo_enhance_bin
    main.cpp
)
target_link_libraries(
    bdo_enhance_bin
    PRIVATE
        bdo_enhance
        yaml-cpp::yaml-cpp
        utility_impl
)

add_executable(
    bdo_enhance_test
    test/test_marketplace.cpp
    test/test_enhance_target.cpp
    test/test_simulation.cpp
)
target_link_libraries(
    bdo_enhance_test
    PRIVATE
        utility_test
        bdo_enhance
        yaml-cpp::yaml-cpp
        GTest::gtest_main
)
target_link_options(bdo_enhance_test PRIVATE --coverage)
gtest_add_tests(
    TARGET bdo_enhance_test
)
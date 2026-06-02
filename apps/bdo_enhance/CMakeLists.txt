find_package(yaml-cpp CONFIG REQUIRED)

include_directories(include)

add_library(
    bdo_enhance
    src/marketplace.cpp
    src/enhance_target.cpp
)
target_link_libraries(
    bdo_enhance
    PRIVATE
        yaml-cpp::yaml-cpp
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
)

add_executable(
    bdo_enhance_test
    test/test_marketplace.cpp
    test/test_enhance_target.cpp
)
target_link_libraries(
    bdo_enhance_test
    PRIVATE
        bdo_enhance
        yaml-cpp::yaml-cpp
        GTest::gtest_main
)
gtest_add_tests(
    TARGET bdo_enhance_test
)
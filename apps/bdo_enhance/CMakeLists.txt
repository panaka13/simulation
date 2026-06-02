add_executable(
    bdo_enhance
    main.cpp
    src/marketplace.cpp
    src/enhance_target.cpp
)

target_include_directories(
    bdo_enhance
    PRIVATE
        include
)

find_package(yaml-cpp CONFIG REQUIRED)

target_link_libraries(
    bdo_enhance
    PRIVATE
        yaml-cpp::yaml-cpp
)
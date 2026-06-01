add_executable(
    bdo_enhance
    main.cpp
)

target_include_directories(
    bdo_enhance
    PRIVATE
        include
)

find_package(nlohmann_json CONFIG REQUIRED)

target_link_libraries(
    bdo_enhance
    PRIVATE
        nlohmann_json::nlohmann_json
)
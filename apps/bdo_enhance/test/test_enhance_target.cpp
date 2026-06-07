#include <string>
#include <unordered_map>

#include <gtest/gtest.h>
#include <yaml-cpp/node/emit.h>
#include <yaml-cpp/node/node.h>
#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/parser.h>

#include "enhance_target.h"

bool operator==(const EnhanceInfo& x, const EnhanceInfo& y) {
    return x.success_rate == y.success_rate       ///
           && x.cron_required == y.cron_required  ///
           && x.materials == y.materials          ///
           && x.agris_essence == y.agris_essence  ///
        ;
}

bool operator==(const EnhanceTargetConfig& x, const EnhanceTargetConfig& y) {
    return x.name == y.name                                       ///
           && x.cron_rate == y.cron_rate                          ///
           && x.fail_result == y.fail_result                      ///
           && x.level_to_enhance_info == y.level_to_enhance_info  ///
        ;
}

TEST(TestEnhanceTargetConfig, YAMLDecode) {
    struct TestCase {
        std::string test_name;
        std::string yaml_str;
        EnhanceTargetConfig expected;
    };
    std::vector<TestCase> test_cases;
    test_cases.push_back(TestCase{
        .test_name = "normal case",
        .yaml_str = R"(
name: target
cron_rate: 0.5
fail_result: 0
levels:
    1:
        success_rate: 0.7
        cron_required: 25
        agris_essence: 10
        materials:
            material_a: 1
            material_b: 2
    2:
        success_rate: 0.5
        cron_required: 50
        agris_essence: 20
        materials:
            material_a: 2
            material_b: 5
)",
        .expected =
            {
                .name = "target",
                .cron_rate = 0.5,
                .fail_result = EnhanceFailResult::DESTROYED,
                .level_to_enhance_info =
                    {
                        {
                            1,
                            {
                                .success_rate = 0.7,
                                .cron_required = 25,
                                .agris_essence = 10,
                                .materials = {{"material_a", 1}, {"material_b", 2}},
                            },
                        },
                        {
                            2,
                            {
                                .success_rate = 0.5,
                                .cron_required = 50,
                                .agris_essence = 20,
                                .materials = {{"material_a", 2}, {"material_b", 5}},
                            },
                        },
                    },
            },
    });

    test_cases.push_back(TestCase{
        .test_name = "fail_result = DOWNGRADE",
        .yaml_str = R"(
fail_result: 1
)",
        .expected =
            {
                .fail_result = EnhanceFailResult::DOWNGRADE,
            },
    });

    for (const auto& test : test_cases) {
        auto node = YAML::Load(test.yaml_str);
        auto config = node.as<EnhanceTargetConfig>();
        EXPECT_EQ(config, test.expected) << "Failed test_case: " << test.test_name;
    }
}

TEST(TestEnhanceTargetConfig, EnhanceTest) {
    constexpr double SUCCESS_THRESHOLD = 0.6;
    constexpr double FAIL_THRESHOLD = 0.4;
    const std::unordered_map<std::string, int> level1_mat{{"material_a", 1}, {"material_b", 2}};
    const std::unordered_map<std::string, int> level2_mat{{"material_a", 2}, {"material_b", 5}};
    EnhanceTargetConfig config{
        .name = "target",
        .cron_rate = SUCCESS_THRESHOLD,
        .fail_result = EnhanceFailResult::DESTROYED,
        .level_to_enhance_info =
            {
                {
                    1,
                    {
                        .success_rate = SUCCESS_THRESHOLD,
                        .cron_required = 25,
                        .agris_essence = 10,
                        .materials = {{"material_a", 1}, {"material_b", 2}},
                    },
                },
                {
                    2,
                    {
                        .success_rate = FAIL_THRESHOLD,
                        .cron_required = 50,
                        .agris_essence = 20,
                        .materials = {{"material_a", 2}, {"material_b", 5}},
                    },
                },
            },
    };

    constexpr int SUCCESS_LEVEL = 1;
    constexpr int FAIL_LEVEL = 2;
    constexpr int ERROR_LEVEL = 3;
    constexpr bool WITH_CRON = true;
    {
        auto new_config = config;
        EnhanceTarget target{new_config};
        // Case 1: enhance success
        {
            auto result = target.enhance(SUCCESS_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::SUCCESS) << "enhance should success";
            EXPECT_EQ(result.cron, 25);
            EXPECT_EQ(result.materials, level1_mat);
        }
        // Case 2: enhance fail, but cron protected
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::DOWNGRADED) << "enhance fail destroyed but protected -> DOWNGRADED";
            EXPECT_EQ(result.cron, 50);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 3: enhance fail and no cron
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::DESTROYED)
                << "enhance fail destroyed and not protected -> DESTROYED";
            EXPECT_EQ(result.cron, 0);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 4: enhance invalid level
        {
            auto result = target.enhance(ERROR_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::ERROR) << "invalid level";
        }
    }
    {
        auto new_config = config;
        new_config.cron_rate = FAIL_THRESHOLD;
        EnhanceTarget target{new_config};
        // Case 1: enhance success
        {
            auto result = target.enhance(SUCCESS_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::SUCCESS) << "enhance should success";
            EXPECT_EQ(result.cron, 25);
            EXPECT_EQ(result.materials, level1_mat);
        }
        // Case 2: enhance fail and cron protection failed
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::DESTROYED)
                << "enhance fail destroyed and protection failed -> DESTROYED";
            EXPECT_EQ(result.cron, 50);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 3: enhance fail and no cron
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::DESTROYED)
                << "enhance fail destroyed and not protected -> DESTROYED";
            EXPECT_EQ(result.cron, 0);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 4: enhance invalid level
        {
            auto result = target.enhance(ERROR_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::ERROR) << "invalid level";
        }
    }
    {
        auto new_config = config;
        new_config.cron_rate = SUCCESS_THRESHOLD;
        new_config.fail_result = EnhanceFailResult::DOWNGRADE;
        EnhanceTarget target{new_config};
        // Case 1: enhance success
        {
            auto result = target.enhance(SUCCESS_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::SUCCESS) << "enhance should success";
            EXPECT_EQ(result.cron, 25);
            EXPECT_EQ(result.materials, level1_mat);
        }
        // Case 2: enhance fail, but cron protected
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::NOCHANGED) << "enhance fail downgraded but protected -> NOCHANGED";
            EXPECT_EQ(result.cron, 50);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 3: enhance fail and no cron
        {
            auto result = target.enhance(FAIL_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::DOWNGRADED)
                << "enhance fail downgraded and not protected -> DOWNGRADED";
            EXPECT_EQ(result.cron, 0);
            EXPECT_EQ(result.materials, level2_mat);
        }
        // Case 4: enhance invalid level
        {
            auto result = target.enhance(ERROR_LEVEL, 0, 0, not WITH_CRON);
            EXPECT_EQ(result.status, EnhanceStatus::ERROR) << "invalid level";
        }
    }
}

TEST(TestEnhanceTargetManager, LiveConfig) {
    auto& manager = EnhanceTargetManager::getInstance();
    EXPECT_TRUE(manager.init());
    EXPECT_FALSE(manager.init());

    EXPECT_NE(manager.find("manos"), nullptr);
    EXPECT_EQ(manager.find("unavailable_target"), nullptr);
}
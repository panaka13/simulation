#include <gtest/gtest.h>
#include <yaml-cpp/node/node.h>

#include "simulation.h"

TEST(TestSimulationConfig, YAMLDecode) {
  const std::string yaml_str = R"(
{
  "target": "manos",
  "target_level": 4,
  "try_count": 100000,
  "use_cron": true,
  "attempt_count": 100
}
)";
  YAML::Node node = YAML::Load(yaml_str);
  auto config = node.as<SimulationConfig>();
  ASSERT_EQ(config.target, "manos");
  ASSERT_EQ(config.target_level, 4);
  ASSERT_EQ(config.try_count, 100000);
  ASSERT_EQ(config.use_cron, true);
  ASSERT_EQ(config.attempt_count, 100);
}


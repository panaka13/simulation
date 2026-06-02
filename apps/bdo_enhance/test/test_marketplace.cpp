#include <gtest/gtest.h>
#include <yaml-cpp/node/node.h>

#include "marketplace.h"

TEST(TestMarketPlaceConfig, YAMLDecode) {
  const std::string yaml_str = R"(
a: 1
b: 2
c: 3
)";
  YAML::Node node = YAML::Load(yaml_str);
  auto config = node.as<MarketPlaceConfig>();
  ASSERT_EQ(config.item_to_prices["a"], 1);
  ASSERT_EQ(config.item_to_prices["b"], 2);
  ASSERT_EQ(config.item_to_prices["c"], 3);
}

TEST(TestMarketPlace, getPrice) {
  MarketPlaceConfig config{
      .item_to_prices =
          {
              {"a", 1},
              {"b", 2},
          },
  };
  auto &marketplace = MarketPlace::getInstance();
  marketplace.init(config);
  ASSERT_EQ(marketplace.getPrice("a"), 1);
  ASSERT_EQ(marketplace.getPrice("b"), 2);
  ASSERT_EQ(marketplace.getPrice("not_found"), -1);
}
#include <gtest/gtest.h>
#include <yaml-cpp/node/node.h>

#include "marketplace.h"

TEST(TestMarketplaceConfig, YAMLDecode) {
  const std::string yaml_str = R"(
a: 1
b: 2
c: 3
)";
  YAML::Node node = YAML::Load(yaml_str);
  auto config = node.as<MarketplaceConfig>();
  ASSERT_EQ(config.item_to_prices["a"], 1);
  ASSERT_EQ(config.item_to_prices["b"], 2);
  ASSERT_EQ(config.item_to_prices["c"], 3);
}

TEST(TestMarketplace, getPrice) {
  MarketplaceConfig config{
      .item_to_prices =
          {
              {"a", 1},
              {"b", 2},
          },
  };
  auto &marketplace = Marketplace::getInstance();
  marketplace.init(config);
  ASSERT_EQ(marketplace.getPrice("a"), 1);
  ASSERT_EQ(marketplace.getPrice("b"), 2);
  ASSERT_EQ(marketplace.getPrice("not_found"), -1);
}
#include <iostream>

#include <yaml-cpp/node/parse.h>
#include <yaml-cpp/yaml.h>

#include "marketplace.h"

int main() {
  auto node = YAML::LoadFile("configs/bdo_enhance/market_price.json");
  auto config = node.as<MarketPlaceConfig>();
  auto &marketplace = MarketPlace::getInstance();
  marketplace.init(std::move(config));
  std::cout << marketplace.getPrice("cron_stone") << std::endl;
}
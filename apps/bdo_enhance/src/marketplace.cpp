#include "marketplace.h"

#include <string>

#include <yaml-cpp/yaml.h>

namespace YAML {
Node convert<MarketPlaceConfig>::encode(const MarketPlaceConfig &rhs) {
  Node node;
  return node;
}

// Decodes a YAML node into your C++ struct
bool convert<MarketPlaceConfig>::decode(const Node &node,
                                        MarketPlaceConfig &rhs) {
  try {
    if (!node.IsMap()) {
      return false;
    }

    for (auto iter = node.begin(); iter != node.end(); iter++) {
      auto key = iter->first.as<std::string>();
      auto value = iter->second.as<int64_t>();
      rhs.item_to_prices[std::move(key)] = value;
    }
  } catch (...) {
    // TODO(log): some key failed
    return false;
  }
  return true;
}
}  // namespace YAML

void MarketPlace::init(MarketPlaceConfig t_config) {
  if (m_init.exchange(true)) {
    return;
  }
  m_item_to_prices = std::move(t_config.item_to_prices);
}

int64_t MarketPlace::getPrice(const std::string &t_name) const {
  auto iter = m_item_to_prices.find(t_name);
  if (iter == m_item_to_prices.end()) {
    return -1;
  }
  return iter->second;
}

MarketPlace &MarketPlace::getInstance() {
  static MarketPlace marketplace;
  return marketplace;
}
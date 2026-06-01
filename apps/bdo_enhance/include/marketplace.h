#pragma once

#include <string>
#include <unordered_map>

#include <yaml-cpp/yaml.h>

struct MarketPlaceConfig {
  std::unordered_map<std::string, int64_t> item_to_prices;
};

namespace YAML {
template <>
struct convert<MarketPlaceConfig> {
  static Node encode(const MarketPlaceConfig &rhs);
  static bool decode(const Node &node, MarketPlaceConfig &rhs);
};
}  // namespace YAML

class MarketPlace {
 public:
  static MarketPlace &getInstance();
  void init(MarketPlaceConfig t_config);
  int64_t getPrice(const std::string &t_name) const;

 private:
  MarketPlace() = default;
  MarketPlace(const MarketPlace &) = delete;
  MarketPlace(MarketPlace &&) = delete;

  std::atomic_bool m_init{false};
  std::unordered_map<std::string, int64_t> m_item_to_prices;
};
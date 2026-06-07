#pragma once

#include <string>
#include <unordered_map>

#include <yaml-cpp/yaml.h>

struct MarketplaceConfig {
  std::unordered_map<std::string, int64_t> item_to_prices;
};

namespace YAML {
template <>
struct convert<MarketplaceConfig> {
  static Node encode(const MarketplaceConfig &rhs);
  static bool decode(const Node &node, MarketplaceConfig &rhs);
};
}  // namespace YAML

class Marketplace {
 public:
  static Marketplace &getInstance();
  void init(MarketplaceConfig t_config);
  int64_t getPrice(const std::string &t_name) const;
  int64_t getCronPrice() const;

 private:
  Marketplace() = default;
  Marketplace(const Marketplace &) = delete;
  Marketplace(Marketplace &&) = delete;

  std::atomic_bool m_init{false};
  std::unordered_map<std::string, int64_t> m_item_to_prices;
};
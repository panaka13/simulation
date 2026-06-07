#include "marketplace.h"

#include <string>

#include <yaml-cpp/yaml.h>

#include "yaml.h"

namespace YAML {
Node convert<MarketplaceConfig>::encode(const MarketplaceConfig &rhs) {
    Node node;
    return node;
}

// Decodes a YAML node into your C++ struct
bool convert<MarketplaceConfig>::decode(const Node &node, MarketplaceConfig &rhs) {
    try {
        loadMap(node, rhs.item_to_prices);
    } catch (...) {
        // TODO(log): some key failed
        return false;
    }
    return true;
}
}  // namespace YAML

void Marketplace::init(MarketplaceConfig t_config) {
    if (m_init.exchange(true)) {
        return;
    }
    m_item_to_prices = std::move(t_config.item_to_prices);
}

int64_t Marketplace::getPrice(const std::string &t_name) const {
    auto iter = m_item_to_prices.find(t_name);
    if (iter == m_item_to_prices.end()) {
        return -1;
    }
    return iter->second;
}
int64_t Marketplace::getCronPrice() const {
    const std::string cron_name = "cron_stone";
    static constexpr int64_t cron_price = 3000000;
    if (auto price = getPrice(cron_name); price == -1) {
        return cron_price;
    } else {
        return price;
    }
}

Marketplace &Marketplace::getInstance() {
    static Marketplace marketplace;
    return marketplace;
}
#include <iostream>

#include <yaml-cpp/yaml.h>

#include "enhance_target.h"
#include "marketplace.h"
#include "simulation.h"

int main() {
    {
        auto& target_manager = EnhanceTargetManager::getInstance();
        target_manager.init();
    }
    {
        auto node = YAML::LoadFile("apps/bdo_enhance/configs/market_price.json");
        auto config = node.as<MarketplaceConfig>();
        Marketplace::getInstance().init(config);
    }
    {
        auto node = YAML::LoadFile("apps/bdo_enhance/configs/simulation.json");
        auto config = node.as<SimulationConfig>();
        Simulation simulator{config};
        simulator.run();
        auto result = simulator.getAverage();
        std::cout << result << std::endl;
    }
}
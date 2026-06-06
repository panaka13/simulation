#pragma once

#include <string>

#include <yaml-cpp/yaml.h>

struct SimulationConfig {
    std::string target;
    int target_level;
    int try_count;
    bool use_cron;
};

namespace YAML {
template <>
struct convert<SimulationConfig> {
    static Node encode(const SimulationConfig &rhs);
    static bool decode(const Node &node, SimulationConfig &rhs);
};

}  // namespace YAML

class Simulation {
   public:
    Simulation(SimulationConfig t_config);
};
#include "simulation.h"

#include "yaml.h"

namespace YAML {
Node convert<SimulationConfig>::encode(const SimulationConfig &rhs) {
    Node node;
    node["target"] = rhs.target;
    node["target_level"] = rhs.target_level;
    node["try_count"] = rhs.try_count;
    node["use_cron"] = rhs.use_cron;
    return node;
}

bool convert<SimulationConfig>::decode(const Node &node,
                                       SimulationConfig &rhs) {
    try {
        loadField(node["target"], rhs.target);
        loadField(node["target_level"], rhs.target_level);
        loadField(node["try_count"], rhs.try_count);
        loadField(node["use_cron"], rhs.use_cron);
    } catch (...) {
        // TODO
        return false;
    }
    return true;
}

}  // namespace YAML
#pragma once

#include <fstream>
#include <string>
#include <unordered_map>

#include <yaml-cpp/yaml.h>

#include "enhance_target.h"

struct SimulationConfig {
    std::string target;
    int target_level;
    int try_count;
    int attempt_count;
    bool use_cron;
};

namespace YAML {
template <>
struct convert<SimulationConfig> {
    static Node encode(const SimulationConfig &rhs);
    static bool decode(const Node &node, SimulationConfig &rhs);
};

}  // namespace YAML

struct AttemptCount {
    int success_count{0};
    int destroy_count{0};
    int downgrade_count{0};
    int nochange_count{0};
};

struct RunResult {
    bool status;
    std::unordered_map<std::string, int64_t> item_amounts;
    std::unordered_map<int, AttemptCount> level_attempts;
    int64_t cron{0};

    int64_t cost() const;
    void recordAttempt(int t_level, const EnhanceResult &t_result);
};
std::ostream &operator<<(std::ostream &t_os, const RunResult &t_result);

struct SimulationResult {
    std::vector<RunResult> run_results;

    int64_t cost() const;
    RunResult average() const;
};

class Simulation {
   public:
    Simulation(SimulationConfig t_config);
    void run();
    int64_t cost() const;
    RunResult getAverage() const;

   private:
    SimulationConfig m_config;
    SimulationResult m_result;
    std::shared_ptr<const EnhanceTarget> m_target{};

    RunResult runOne();
};
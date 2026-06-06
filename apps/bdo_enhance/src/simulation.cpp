#include "simulation.h"

#include "enhance_target.h"
#include "marketplace.h"
#include "yaml.h"

namespace YAML {
Node convert<SimulationConfig>::encode(const SimulationConfig &rhs) {
    Node node;
    node["target"] = rhs.target;
    node["target_level"] = rhs.target_level;
    node["try_count"] = rhs.try_count;
    node["use_cron"] = rhs.use_cron;
    node["attempt_count"] = rhs.attempt_count;
    return node;
}

bool convert<SimulationConfig>::decode(const Node &node, SimulationConfig &rhs) {
    try {
        loadField(node["target"], rhs.target);
        loadField(node["target_level"], rhs.target_level);
        loadField(node["try_count"], rhs.try_count);
        loadField(node["use_cron"], rhs.use_cron);
        loadField(node["attempt_count"], rhs.attempt_count);
    } catch (...) {
        // TODO
        return false;
    }
    return true;
}

}  // namespace YAML

void RunResult::recordAttempt(int t_level, const EnhanceResult &t_result) {
    if (t_result.status == EnhanceStatus::ERROR) {
        return;
    }
    cron += t_result.cron;
    for (const auto &[item, amount] : t_result.materials) {
        item_amounts[item] += amount;
    }
    auto &attempt = level_attempts[t_level];
    switch (t_result.status) {
        case EnhanceStatus::SUCCESS:
            attempt.success_count += 1;
            break;
        case EnhanceStatus::DESTROYED:
            attempt.destroy_count += 1;
            break;
        case EnhanceStatus::DOWNGRADED:
            attempt.downgrade_count += 1;
            break;
        case EnhanceStatus::NOCHANGED:
            attempt.nochange_count += 1;
            break;
        default:
            break;
    }
}

int64_t RunResult::cost() const {
    auto &marketplace = Marketplace::getInstance();
    int64_t total_cost = 0;
    for (const auto &[name, amount] : item_amounts) {
        auto price = marketplace.getPrice(name);
        if (price != -1) {
            total_cost += price * amount;
        }
    }
    return total_cost;
}

int64_t SimulationResult::cost() const {
    int64_t sum_cost = 0;
    for (const auto &result : run_results) {
        sum_cost += result.cost();
    }
    return sum_cost;
}

Simulation::Simulation(SimulationConfig t_config) : m_config(std::move(t_config)) {
    auto &manager = EnhanceTargetManager::getInstance();
    m_target = manager.find(m_config.target);
}

void Simulation::run() {
    if (!m_target) {
        return;
    }
    SimulationResult result;
    for (int i = 0; i < m_config.try_count; i++) {
        auto one_result = runOne();
        if (one_result.status) {
            result.run_results.push_back(std::move(one_result));
        }
    }
}

RunResult Simulation::runOne() {
    RunResult result;
    result.status = 0;
    int current_level = 0;
    int attempt_cnt = 0;
    while (current_level != m_config.target_level) {
        auto enhance_result = m_target->enhance(current_level + 1, 0, m_config.use_cron);
        if (enhance_result.status == EnhanceStatus::ERROR) {
            return result;
        }
        result.recordAttempt(current_level, enhance_result);
        attempt_cnt += 1;
        if (attempt_cnt > m_config.attempt_count) {
            break;
        }
    }
    result.status = 1;
    return result;
}

int64_t Simulation::cost() const { return m_result.cost(); }
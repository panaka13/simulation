#include "simulation.h"

#include <glog/logging.h>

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
        LOG(ERROR) << "Fail to parse SimulationConfig from yaml";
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
    total_cost += cron * marketplace.getCronPrice();
    return total_cost;
}

std::ostream &operator<<(std::ostream &t_os, const RunResult &t_result) {
    std::stringstream sync;
    sync << "attempt: " << std::endl;
    for (const auto &[level, attempt] : t_result.level_attempts) {
        sync << "level: " << level << ", attempt count: (succ: " << attempt.success_count
             << ", des: " << attempt.destroy_count << ", down: " << attempt.downgrade_count
             << ", nochange: " << attempt.nochange_count << ")\n";
    }
    for (const auto &[item, amount] : t_result.item_amounts) {
        sync << "item: " << item << ", amount: " << amount << std::endl;
    }
    sync << "cron: " << t_result.cron << std::endl;
    sync << "cost: " << t_result.cost();
    t_os << sync.str();
    return t_os;
}

int64_t SimulationResult::cost() const {
    int64_t sum_cost = 0;
    for (const auto &result : run_results) {
        sum_cost += result.cost();
    }
    return sum_cost;
}

RunResult SimulationResult::average() const {
    RunResult avg;
    for (const auto &result : run_results) {
        avg.cron += result.cron;
        for (const auto &[level, attempt] : result.level_attempts) {
            avg.level_attempts[level].destroy_count += attempt.destroy_count;
            avg.level_attempts[level].downgrade_count += attempt.downgrade_count;
            avg.level_attempts[level].success_count += attempt.success_count;
            avg.level_attempts[level].nochange_count += attempt.nochange_count;
        }
        for (const auto &[item, amount] : result.item_amounts) {
            avg.item_amounts[item] += amount;
        }
    }
    avg.cron /= run_results.size();
    for (auto &[level, attempt] : avg.level_attempts) {
        attempt.destroy_count /= run_results.size();
        attempt.downgrade_count /= run_results.size();
        attempt.success_count /= run_results.size();
        attempt.nochange_count /= run_results.size();
    }
    for (auto &[item, amount] : avg.item_amounts) {
        amount /= run_results.size();
    }
    return avg;
}

Simulation::Simulation(SimulationConfig t_config) : m_config(std::move(t_config)) {
    auto &manager = EnhanceTargetManager::getInstance();
    m_target = manager.find(m_config.target);
}

void Simulation::run() {
    if (!m_target) {
        return;
    }
    for (int i = 0; i < m_config.try_count; i++) {
        auto one_result = runOne();
        if (one_result.status) {
            m_result.run_results.push_back(std::move(one_result));
        }
    }
    LOG(INFO) << "run_count: " << m_result.run_results.size();
}

RunResult Simulation::runOne() {
    RunResult result;
    result.status = 0;
    int current_level = 0;
    int attempt_cnt = 0;
    int base_cnt = 1;
    std::vector<int> agris{m_config.target_level, 0};
    while (current_level != m_config.target_level) {
        auto enhance_result = m_target->enhance(current_level + 1, 0, agris[current_level], m_config.use_cron);
        LOG(INFO) << "Target level: " << current_level + 1 << ", cron: " << m_config.use_cron
                  << ", result: " << to_string(enhance_result.status);
        if (enhance_result.status == EnhanceStatus::ERROR) {
            return result;
        }
        result.recordAttempt(current_level + 1, enhance_result);
        attempt_cnt += 1;
        if (attempt_cnt > m_config.attempt_count) {
            break;
        }
        switch (enhance_result.status) {
            case EnhanceStatus::SUCCESS: {
                agris[current_level] = 0;
                current_level += 1;
            } break;
            case EnhanceStatus::DOWNGRADED: {
                agris[current_level] += 1;

                if (current_level != 0) {
                    current_level -= 1;
                }
            } break;
            case EnhanceStatus::DESTROYED: {
                agris[current_level] += 1;
                current_level = 0;
                base_cnt += 1;
            } break;
            case EnhanceStatus::NOCHANGED: {
                agris[current_level] += 1;
            } break;
            default:
                break;
        }
    }
    result.item_amounts[m_target->getBaseName()] = base_cnt;
    result.status = 1;
    return result;
}

int64_t Simulation::cost() const { return m_result.cost(); }

RunResult Simulation::getAverage() const { return m_result.average(); }
#include "enhance_target.h"

#include <yaml-cpp/yaml.h>

#include "random.h"
#include "yaml.h"

namespace YAML {

Node convert<EnhanceInfo>::encode(const EnhanceInfo &rhs) {
    Node node;
    node["success_rate"] = rhs.success_rate;
    node["cron_required"] = rhs.cron_required;
    node["agris_essence"] = rhs.agris_essence;
    auto materials = node["materials"];
    for (const auto &[material, amount] : rhs.materials) {
        materials[material] = amount;
    }
    return node;
}

bool convert<EnhanceInfo>::decode(const Node &node, EnhanceInfo &rhs) {
    try {
        if (!node.IsMap()) {
            return false;
        }
        loadField(node["cron_required"], rhs.cron_required);
        loadField(node["success_rate"], rhs.success_rate);
        loadField(node["agris_essence"], rhs.agris_essence);
        loadMap(node["materials"], rhs.materials);
        return true;
    } catch (...) {
        // TODO(log): some key failed
    }
    return false;
}

Node convert<EnhanceTargetConfig>::encode(const EnhanceTargetConfig &rhs) {
    Node node;
    node["name"] = rhs.name;
    node["cron_rate"] = rhs.cron_rate;
    node["base"] = rhs.base;
    for (const auto &[level, enhance_info] : rhs.level_to_enhance_info) {
        node["levels"][level] = enhance_info;
    }
    node["fail_result"] = int(rhs.fail_result);
    return node;
}

bool convert<EnhanceTargetConfig>::decode(const Node &node, EnhanceTargetConfig &rhs) {
    try {
        if (!node.IsMap()) {
            return false;
        }
        loadField(node["name"], rhs.name);
        loadField(node["cron_rate"], rhs.cron_rate);
        loadField(node["base"], rhs.base);
        if (node["fail_result"].IsDefined()) {
            switch (node["fail_result"].as<int>()) {
                case 1:
                    rhs.fail_result = EnhanceFailResult::DOWNGRADE;
                    break;
                case 0:
                    rhs.fail_result = EnhanceFailResult::DESTROYED;
                    break;
                default:
                    return false;
            }
        }
        const auto &levels = node["levels"];
        if (levels.IsDefined()) {
            if (!levels.IsMap()) {
                return false;
            }
            for (auto iter = levels.begin(); iter != levels.end(); iter++) {
                std::string key_str = iter->first.as<std::string>();
                auto key = std::stoi(key_str);
                auto value = iter->second.as<EnhanceInfo>();
                rhs.level_to_enhance_info[key] = value;
            }
        }
        return true;
    } catch (YAML::Exception e) {
        // TODO(log): some key failed
    }
    return false;
}

}  // namespace YAML

EnhanceTarget::EnhanceTarget(EnhanceTargetConfig t_config) {
    config = std::move(t_config);
    switch (config.fail_result) {
        case EnhanceFailResult::DESTROYED:
            cron_status = EnhanceStatus::DOWNGRADED;
            fail_status = EnhanceStatus::DESTROYED;
            break;
        case EnhanceFailResult::DOWNGRADE:
            cron_status = EnhanceStatus::NOCHANGED;
            fail_status = EnhanceStatus::DOWNGRADED;
            break;
    }
}

EnhanceResult EnhanceTarget::enhance(int t_level, int t_failstack, int t_agris, bool t_use_cron) const {
    EnhanceResult result;
    auto iter = config.level_to_enhance_info.find(t_level);
    if (iter == config.level_to_enhance_info.end()) {
        result.status = EnhanceStatus::ERROR;
        return result;
    }
    result.materials = iter->second.materials;
    if (t_agris == iter->second.agris_essence ) {
        result.status = EnhanceStatus::SUCCESS;
        return result;
    }
    if (t_use_cron) {
        result.cron = iter->second.cron_required;
    }
    if (random(iter->second.success_rate)) {
        result.status = EnhanceStatus::SUCCESS;
        return result;
    }
    if (!t_use_cron) {
        result.status = fail_status;
    } else {
        if (random(this->config.cron_rate)) {
            result.status = cron_status;
        } else {
            result.status = fail_status;
        }
    }
    return result;
}

const std::string &EnhanceTarget::getBaseName() const {
    return config.base;
}

std::string_view to_string(EnhanceStatus status) {
    switch (status) {
        case EnhanceStatus::ERROR: return "ERROR";
        case EnhanceStatus::DESTROYED: return "DESTROYED";
        case EnhanceStatus::DOWNGRADED: return "DOWNGRADED";
        case EnhanceStatus::SUCCESS: return "SUCCESS";
        case EnhanceStatus::NOCHANGED: return "NOCHANGED";
    }
}

EnhanceTargetManager &EnhanceTargetManager::getInstance() {
    static EnhanceTargetManager instance;
    return instance;
}

bool EnhanceTargetManager::init() {
    if (m_inited.exchange(true)) {
        return false;
    }
    {
        auto manos = loadFromFile("apps/bdo_enhance/configs/target/manos.json");
        m_targets["manos"] = std::make_shared<EnhanceTarget>(std::move(manos));
    }
    return true;
}

std::shared_ptr<const EnhanceTarget> EnhanceTargetManager::find(const std::string& t_name) const {
    auto iter = m_targets.find(t_name);
    if (iter == m_targets.end()) {
        return nullptr;
    }
    return iter->second;
}

EnhanceTarget EnhanceTargetManager::loadFromFile(const std::string &t_filename) {
    YAML::Node node = YAML::LoadFile(t_filename);
    auto config = node.as<EnhanceTargetConfig>();
    return EnhanceTarget{std::move(config)};
}

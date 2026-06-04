#include "enhance_target.h"

#include <yaml-cpp/node/emit.h>

#include "random.h"
#include "yaml.h"

namespace YAML {

Node convert<EnhanceInfo>::encode(const EnhanceInfo &rhs) {
    Node node;
    node["success_rate"] = rhs.success_rate;
    node["cron_required"] = rhs.cron_required;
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
    for (const auto &[level, enhance_info] : rhs.level_to_enhance_info) {
        node["levels"][level] = enhance_info;
    }
    node["fail_result"] = int(rhs.fail_result);
    return node;
}

bool convert<EnhanceTargetConfig>::decode(const Node &node,
                                          EnhanceTargetConfig &rhs) {
    try {
        if (!node.IsMap()) {
            return false;
        }
        loadField(node["name"], rhs.name);
        loadField(node["cron_rate"], rhs.cron_rate);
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
        const auto & levels = node["levels"];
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


EnhanceStatus EnhanceTarget::enhance(int t_level, int t_failstack,
                                     bool t_use_cron) {
    auto iter = config.level_to_enhance_info.find(t_level);
    if (iter == config.level_to_enhance_info.end()) {
        return EnhanceStatus::ERROR;
    }
    if (random(iter->second.success_rate)) {
        return EnhanceStatus::SUCCESS;
    }
    if (!t_use_cron) {
        return fail_status;
    }
    if (random(this->config.cron_rate)) {
        return cron_status;
    } else {
        return fail_status;
    }
}
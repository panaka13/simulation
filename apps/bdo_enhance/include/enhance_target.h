#pragma once

#pragma once

#include <string>
#include <unordered_map>

#include <yaml-cpp/yaml.h>

enum class EnhanceFailResult { DESTROYED = 0, DOWNGRADE = 1 };

struct EnhanceInfo {
    double success_rate{0};
    int cron_required{0};
    int agris_essence{-1};
    std::unordered_map<std::string, int> materials;
};

struct EnhanceTargetConfig {
    std::string name;
    std::string base;
    double cron_rate{0.6};
    EnhanceFailResult fail_result{EnhanceFailResult::DESTROYED};
    std::unordered_map<int, EnhanceInfo> level_to_enhance_info;
};

namespace YAML {
template <>
struct convert<EnhanceInfo> {
    static Node encode(const EnhanceInfo &rhs);
    static bool decode(const Node &node, EnhanceInfo &rhs);
};

template <>
struct convert<EnhanceTargetConfig> {
    static Node encode(const EnhanceTargetConfig &rhs);
    static bool decode(const Node &node, EnhanceTargetConfig &rhs);
};

}  // namespace YAML

enum class EnhanceStatus { ERROR = 0, SUCCESS, DOWNGRADED, DESTROYED, NOCHANGED };
std::string_view to_string(EnhanceStatus t_status);

struct EnhanceResult {
    EnhanceStatus status{EnhanceStatus::ERROR};
    int cron{0};
    std::unordered_map<std::string, int> materials;
};

class EnhanceTarget {
   public:
    EnhanceTarget(EnhanceTargetConfig t_config);
    EnhanceResult enhance(int t_level, int t_failstack, int t_agris, bool t_use_cron) const;
    const std::string &getBaseName() const;

   private:
    EnhanceTargetConfig config;
    EnhanceStatus cron_status{EnhanceStatus::ERROR};
    EnhanceStatus fail_status{EnhanceStatus::ERROR};
};

class EnhanceTargetManager {
   public:
    static EnhanceTargetManager &getInstance();
    bool init();
    std::shared_ptr<const EnhanceTarget> find(const std::string &t_target) const;

   private:
    std::atomic_bool m_inited{false};
    std::unordered_map<std::string, std::shared_ptr<const EnhanceTarget>> m_targets;

   private:
    EnhanceTargetManager() = default;
    EnhanceTarget loadFromFile(const std::string &t_filename);
};
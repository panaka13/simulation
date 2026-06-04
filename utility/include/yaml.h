#pragma once

#include <yaml-cpp/yaml.h>

template <typename T>
void loadField(const YAML::Node& t_node, T& t_dst);

template <typename V>
concept VectorLike = requires(V v, typename V::value_type t) {
    v.push_back(t);
    v.emplace_back(t);
};
template <typename V>
    requires VectorLike<V>
void loadArray(const YAML::Node& t_node, V& t_dst);

template <typename M>
concept MapStringLike = std::same_as<typename M::key_type, std::string> &&
                  requires(M m, typename M::key_type k) {
                      typename M::key_type;
                      typename M::mapped_type;

                      { m[k] } -> std::same_as<typename M::mapped_type&>;
                  };
template <typename M>
    requires MapStringLike<M>
void loadMap(const YAML::Node& t_node, M& t_dst);

// Implementaion
template <typename T>
void loadField(const YAML::Node& t_node, T& t_dst) {
    if (!t_node.IsDefined()) {
        return;
    }
    t_dst = t_node.as<T>();
}

template <typename V>
    requires VectorLike<V>
void loadArray(const YAML::Node& t_node,  V& t_dst) {
    if (!t_node.IsDefined() || !t_node.IsSequence()) {
        return;
    }
    for (const auto& element : t_node) {
        auto converted = element.as<typename V::value_type>();
        t_dst.push_back(converted);
    }
}

template <typename M>
    requires MapStringLike<M>
void loadMap(const YAML::Node& t_node, M& t_dst) {
    if (!t_node.IsDefined() || !t_node.IsMap()) {
        return;
    }
    for (auto iter = t_node.begin(); iter != t_node.end(); iter++) {
        auto key = iter->first.as<std::string>();
        auto value = iter->second.as<typename M::mapped_type>();
        t_dst[key] = value;
    }
}
#include <random>

#include "random.h"

bool random(double t_threshold) {
#ifndef UNIT_TEST
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dis(0, 1.0);
    return dis(gen) < t_threshold;
#else
    constexpr float value = 0.5;
    return value < t_threshold;
#endif
}
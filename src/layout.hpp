#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

struct Level {
    char const* name;
    int minSpikes, maxSpikes, rest;
    int gap, step;
};

inline Level const& levelInfo(int d) {
    static Level const levels[10] = {
        {"Easy", 1, 1, 6, 5, 4},         {"Normal", 1, 2, 6, 5, 3},
        {"Hard", 1, 2, 5, 4, 3},         {"Harder", 1, 2, 4, 4, 3},
        {"Insane", 1, 3, 4, 4, 2},       {"Easy Demon", 1, 3, 3, 3, 3},
        {"Medium Demon", 1, 3, 3, 3, 2}, {"Hard Demon", 2, 3, 2, 3, 2},
        {"Insane Demon", 2, 3, 2, 2, 3}, {"Extreme Demon", 3, 3, 2, 2, 2},
    };
    return levels[std::clamp(d, 1, 10) - 1];
}

struct LayoutGen {
    static constexpr double BLOCK = 30.0;
    static constexpr double SPEED = 311.58;

    std::string out;
    std::mt19937 rng;
    double x;
    int diff;
    int height = 0;
    int minRest = 0;
    int lastPattern = -1;
    std::vector<int> bag;
    double time = 0;
    double total = 30;
    bool wave = true;
    bool cube = true;
    bool spikes = true, orbs = true, pads =

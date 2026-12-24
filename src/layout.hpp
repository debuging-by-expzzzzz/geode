#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

struct Level {
    char const* name;
    int minSpikes, maxSpikes, rest; // шипы подряд и запас между препятствиями
    int gap, step;                  // вейв: высота прохода и как часто он сдвигается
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

// Координаты как в строке уровня: клетка 30, ряд 0 стоит на земле (y = 15).
struct LayoutGen {
    static constexpr double BLOCK = 30.0;
    static constexpr double SPEED = 311.58; // обычная скорость, units/sec

    std::string out;
    std::mt19937 rng;
    double x;
    int diff;
    int height = 0;    // высота прохода вейва (клетки), 0 = по сложности
    int minRest = 0;   // минимальный запас после последнего препятствия
    int lastPattern = -1;
    std::vector<int> bag;  // паттерны, которые ещё не выпадали в этом круге
    double time

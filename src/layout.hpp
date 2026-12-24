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
    double time = 0;       // сколько секунд уже построено
    double total = 30;     // заказанная длина
    bool wave = true;
    bool cube = true;
    bool spikes = true, orbs = true, pads = true, platforms = true;

    LayoutGen(double startX, int difficulty, unsigned seed) : rng(seed), x(startX), diff(difficulty) {}

    int rand(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }

    void add(int id, double px, double py, bool flipY = false) {
        out += "1," + std::to_string(id) + ",2," + std::to_string((int)std::lround(px)) +
               ",3," + std::to_string((int)std::lround(py)) + (flipY ? ",5,1;" : ";");
    }
    void cell(int id, int col, int row, bool flipY = false) {
        add(id, x + col * BLOCK, 15 + row * BLOCK, flipY);
    }

    // Возвращает ширину препятствия в клетках
    int cubePattern() {
        std::vector<int> ids;
        if (spikes) ids.push_back(0);
        if (platforms) { ids.push_back(1); ids.push_back(3); }
        if (pads) ids.push_back(2);
        if (orbs && diff > 2) ids.push_back(4);
        if (spikes && platforms) { ids.push_back(5); ids.push_back(6); }
        if (pads && spikes) ids.push_back(7);
        if (ids.empty()) ids.push_back(1);
        // «мешок»: сначала выпадают все паттерны, потом новый круг
        if (bag.empty()) {
            bag = ids;
            std::shuffle(bag.begin(), bag.end(), rng);
            if (bag.size() > 1 && bag.back() == lastPattern) std::swap(bag.front(), bag.back());
        }
        lastPattern = bag.back();
        bag.pop_back();
        switch (lastPattern) {
            case 0: { // шипы
                int low = time < total * 0.5 ? 1 : levelInfo(diff).minSpikes;
                int n = rand(low, levelInfo(diff).maxSpikes);
                minRest = 2;
                for (int i = 0; i < n; i++) cell(8, i, 0);
                return n;
            }
            case 1: { // платформа
                int len = rand(3, 6);
                minRest = 3;
                for (int i = 0; i < len; i++) cell(1, i, 0);
                return len;
            }
            case 2: { // жёлтый пад через шипы
                minRest = 2;
                add(35, x, 2);
                for (int i = 2; i <= 4; i++) cell(8, i, 0);
                return 8;
            }
            case 3: { // ступеньки
                minRest = 4;
                for (int i = 0; i < 3; i++) cell(1, i, 0);
                for (int i = 5; i < 8; i++) { cell(1, i, 0); cell(1, i, 1); }
                return 8;
            }
            case 5: { // островки над шипами
                minRest = 4;
                int islands = rand(2, diff > 5 ? 4 : 3);

#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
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
        {"Easy", 1, 1, 6, 5, 4},         {"Normal", 1, 2, 5, 5, 3},
        {"Hard", 2, 3, 3, 4, 3},         {"Harder", 2, 3, 3, 4, 3},
        {"Insane", 2, 3, 2, 4, 2},       {"Easy Demon", 2, 3, 2, 3, 3},
        {"Medium Demon", 2, 3, 2, 3, 2}, {"Hard Demon", 2, 3, 2, 3, 2},
        {"Insane Demon", 3, 3, 2, 2, 3}, {"Extreme Demon", 3, 3, 2, 2, 2},
    };
    return levels[std::clamp(d, 1, 10) - 1];
}

// Координаты как в строке уровня: клетка 30, ряд 0 стоит на земле (y = 15).
struct LayoutGen {
    static constexpr double BLOCK = 30.0;
    static constexpr double SPEED = 311.58; // обычная скорость, units/sec

    std::string out;
    std::mt19937_64 rng;
    double x;
    int diff;
    int height = 0;    // высота прохода вейва (клетки), 0 = по сложности
    int minRest = 0;   // минимальный запас после последнего препятствия
    int lastPattern = -1;
    std::vector<int> bag;  // паттерны, которые ещё не выпадали в этом круге
    double time = 0;       // сколько секунд уже построено
    double total = 30;     // заказанная длина
    double offset = 0, t0 = 0, beatTime = 0.46; // для синка, в секундах
    bool wave = true;
    bool cube = true;
    bool spikes = true, orbs = true, pads = true, platforms = true;

    LayoutGen(double startX, int difficulty, std::uint64_t seed) : rng(seed), x(startX), diff(difficulty) {}

    int rand(int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); }

    void add(int id, double px, double py, bool flipY = false) {
        out += "1," + std::to_string(id) + ",2," + std::to_string((int)std::lround(px)) +
               ",3," + std::to_string((int)std::lround(py)) + (flipY ? ",5,1;" : ";");
    }
    void cell(int id, int col, int row, bool flipY = false) {
        add(id, x + col * BLOCK, 15 + row * BLOCK, flipY);
    }

#include "cube.hpp"
#include "wave.hpp"

    std::string generate(int seconds, int bpm) {
        beatTime = 60.0 / bpm;
        t0 = x / SPEED; // момент уровня, где начинается генерация
        total = seconds;
        double nextWave = rand(3, 7);
        while (seconds - time > 0.5) {
            double left = seconds - time;
            if (wave && left >= 4 && (!cube || time >= nextWave)) {
                // не оставлять в конце огрызок короче 3 секунд
                double length = rand(5, 9);
                if (left - length < 3) length = left;
                if (!cube) length = left; // онли вейв: без кубовых вставок
                waveSection(length);
                nextWave = time + rand(3, 7);
                continue;
            }
            if (!cube && left < 4) break;
            // сдвигаем препятствие так, чтобы прыжок перед ним попал в долю
            double grid = diff >= 3 ? beatTime / 2 : beatTime;
            double tap = t0 + time - 45.0 / SPEED - offset;
            double delta = std::ceil(tap / grid) * grid - tap;
            x += delta * SPEED;
            time += delta;
            size_t before = out.size();
            int width = cubePattern();
            int rest = std::max(levelInfo(diff).rest, minRest) + (diff < 3 && time < total / 3 ? 1 : 0);
            double length = (width + rest) * BLOCK;
            if (time + length / SPEED > seconds) {
                out.resize(before);
                break;
            }
            x += length;
            time += length / SPEED;
        }
        double tail = std::max(0.0, seconds - time) * SPEED;
        add(1, x + tail, 15 + 12 * BLOCK);
        return out;
    }
};

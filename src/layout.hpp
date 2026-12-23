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
        // не повторять один и тот же паттерн подряд
        if (ids.size() > 1) ids.erase(std::remove(ids.begin(), ids.end(), lastPattern), ids.end());
        lastPattern = ids[rand(0, (int)ids.size() - 1)];
        switch (lastPattern) {
            case 0: { // шипы
                int n = rand(levelInfo(diff).minSpikes, levelInfo(diff).maxSpikes);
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
                for (int k = 0; k < islands; k++) {
                    cell(1, k * 4, 0); cell(1, k * 4 + 1, 0);
                    if (k + 1 < islands) { cell(8, k * 4 + 2, 0); cell(8, k * 4 + 3, 0); }
                }
                return islands * 4 - 2;
            }
            case 6: { // шип на длинной платформе
                minRest = 4;
                for (int i = 0; i < 9; i++) cell(1, i, 0);
                cell(8, 5, 1);
                return 9;
            }
            case 7: { // розовый пад через шип
                minRest = 3;
                add(140, x, 2);
                cell(8, 2, 0);
                return 5;
            }
            default: { // жёлтый орб над шипами
                minRest = 2;
                for (int i = 2; i <= 6; i++) cell(8, i, 0);
                cell(36, 4, 1);
                return 10;
            }
        }
    }

    // стена из cube порталов, чтобы нельзя было пролететь мимо
    void cubeExit() {
        for (int i = 0; i < 4; i++) add(12, x, 45 + i * 90);
        x += 10 * BLOCK;
    }

    // порталы на всю высоту прохода, чтобы их нельзя было пропустить
    void gate(int id, int bottom, int gap) {
        for (int r = bottom; r < bottom + gap; r++) add(id, x, 15 + r * BLOCK);
    }

    void waveSection() {
        add(660, x, 45); // wave портал
        x += 9 * BLOCK;
        int baseGap = height > 0 ? height : levelInfo(diff).gap;
        int gap = baseGap, bottom = 2, dir = 1;
        bool mini = false, flipped = false;
        int speed = 201, style = -1;
        int parts = rand(3, 5);
        for (int part = 0; part < parts; part++) {
            // 0 зигзаг, 1 спам по прямой, 2 длинные диагонали, 3 пила
            int next = rand(0, 3);
            if (next == style) next = (next + 1) % 4;
            style = next;
            gap = style == 1 ? std::max(2, baseGap - 1) : baseGap;
            bottom = std::clamp(bottom, 1, 9 - gap);

            // смена режима между кусками
            if (part > 0) {
                if (diff >= 6 && rand(0, 1)) {
                    speed = diff >= 8 ? rand(201, 203) : rand(201, 202);
                    gate(speed, bottom, gap);
                }
                if (diff >= 7 && rand(0, 2) == 0) {
                    mini = !mini;
                    gate(mini ? 101 : 99, bottom, gap);
                }
                if (diff >= 5 && rand(0, 2) == 0) {
                    flipped = !flipped;
                    gate(flipped ? 11 : 10, bottom, gap);
                }
            }

            int step = levelInfo(diff).step;
            int columns = rand(12, 22);
            for (int c = 0; c < columns; c++) {
                for (int r = 0; r < bottom; r++) cell(1, 0, r);
                for (int r = bottom + gap; r < 10; r++) cell(1, 0, r);
                x += BLOCK;
                if (style == 1 || c % step != step - 1) continue;
                bool turn = style == 0 ? rand(0, 2) == 0 : style == 3 ? (c / step) % 2 == 1 : false;
                if (turn || bottom + dir < 1 || bottom + dir > 9 - gap) dir = -dir;
                if (bottom + dir >= 1 && bottom + dir <= 9 - gap) bottom += dir;
            }
        }
        // вернуть всё к обычному перед кубом
        if (speed != 201) gate(201, bottom, gap);
        if (mini) gate(99, bottom, gap);
        if (flipped) gate(10, bottom, gap);
        x += 3 * BLOCK;
        cubeExit();
    }

    std::string generate(int seconds, int bpm) {
        double beat = SPEED * 60.0 / bpm;
        double end = x + SPEED * seconds;
        double nextWave = x + SPEED * rand(4, 9);
        while (x < end) {
            if (wave && (!cube || x >= nextWave)) {
                waveSection();
                nextWave = x + SPEED * rand(4, 9);
                continue;
            }
            double start = x;
            int width = cubePattern();
            int rest = std::max(levelInfo(diff).rest, minRest);
            x = start + std::ceil((width + rest) * BLOCK / beat) * beat;
        }
        return out;
    }
};

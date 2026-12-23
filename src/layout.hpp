#pragma once
#include <algorithm>
#include <cmath>
#include <random>
#include <string>

// Координаты как в строке уровня: клетка 30, ряд 0 стоит на земле (y = 15).
struct LayoutGen {
    static constexpr double BLOCK = 30.0;
    static constexpr double SPEED = 311.58; // обычная скорость, units/sec

    std::string out;
    std::mt19937 rng;
    double x;
    int diff;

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
        switch (rand(0, diff == 1 ? 2 : 4)) {
            case 0: { // шипы
                int n = rand(1, diff);
                for (int i = 0; i < n; i++) cell(8, i, 0);
                return n;
            }
            case 1: { // платформа
                int len = rand(3, 6);
                for (int i = 0; i < len; i++) cell(1, i, 0);
                return len;
            }
            case 2: { // жёлтый пад через шипы
                add(35, x, 2);
                for (int i = 2; i <= 4; i++) cell(8, i, 0);
                return 8;
            }
            case 3: { // ступеньки
                for (int i = 0; i < 3; i++) cell(1, i, 0);
                for (int i = 5; i < 8; i++) { cell(1, i, 0); cell(1, i, 1); }
                return 8;
            }
            default: { // жёлтый орб над шипами
                for (int i = 2; i <= 6; i++) cell(8, i, 0);
                cell(36, 4, 1);
                return 10;
            }
        }
    }

    void shipSection() {
        add(13, x, 45); // ship портал
        x += 9 * BLOCK;
        int gap = 6 - diff;          // 5 / 4 / 3 клетки
        if (gap < 4) gap = 4;
        int bottom = 3;
        int columns = rand(5, 7);
        for (int c = 0; c < columns; c++) {
            for (int w = 0; w < 2; w++) {
                for (int r = 0; r < bottom; r++) cell(1, w, r);
                for (int r = bottom + gap; r < 10; r++) cell(1, w, r);
            }
            x += (diff == 3 ? 7 : 8) * BLOCK;
            bottom = std::clamp(bottom + rand(-1, 1), 1, 9 - gap);
        }
        for (int i = 0; i < 4; i++) add(12, x, 45 + i * 90); // стена cube порталов
        x += 10 * BLOCK;
    }

    std::string generate(int seconds, int bpm, bool ship) {
        double beat = SPEED * 60.0 / bpm;
        double end = x + SPEED * seconds;
        double nextShip = x + SPEED * 12;
        while (x < end) {
            if (ship && x >= nextShip) {
                shipSection();
                nextShip = x + SPEED * 12;
                continue;
            }
            double start = x;
            int width = cubePattern();
            int rest = 7 - diff; // запас на приземление
            x = start + std::ceil((width + rest) * BLOCK / beat) * beat;
        }
        return out;
    }
};

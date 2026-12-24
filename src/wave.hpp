// часть структуры LayoutGen, подключается из layout.hpp
    // стена из cube порталов, чтобы нельзя было пролететь мимо
    void cubeExit() {
        for (int i = 0; i < 4; i++) add(12, x, 45 + i * 90);
        x += 10 * BLOCK;
    }
    // порталы на всю высоту прохода, чтобы их нельзя было пропустить
    void gate(int id, int bottom, int gap) {
        for (int r = bottom; r < bottom + gap; r++) add(id, x, 15 + r * BLOCK);
    }
    // наклонный блок 45 градусов (id 289), с отражением по X и Y
    void slope(int row, bool flipX, bool flipY) {
        add(289, x, 15 + row * BLOCK, flipY);
        if (flipX) out.insert(out.size() - 1, ",4,1");
    }
    static double unitsPerSec(int portal) {
        return portal == 203 ? 468.0 : portal == 202 ? 387.42 : SPEED;
    }
    void waveSection(double seconds) {
        double stop = time + seconds - 1.3; // 1.3 с уходит на выход
        add(660, x, 45); // wave портал
        x += 9 * BLOCK;
        time += 9 * BLOCK / SPEED;
        int baseGap = height > 0 ? height : levelInfo(diff).gap;
        int gap = baseGap, bottom = 2, dir = 1;
        bool mini = false, flipped = false;
        int speed = 201, style = -1;
        std::vector<int> styles;
        for (int part = 0; time < stop; part++) {
            // 0 зигзаг, 1 спам по прямой, 2 диагонали, 3 пила, 4 ступеньки, 5 шипы
            if (part % 2 == 0) {
                style = 4; // каждый второй кусок это ступеньки
            } else {
                if (styles.empty()) {
                    styles = {0, 1, 2, 3, 5};
                    std::shuffle(styles.begin(), styles.end(), rng);
                }
                style = styles.back();
                styles.pop_back();
            }
            gap = style == 1 ? std::max(2, baseGap - 1) : style == 4 ? std::max(3, baseGap) :
                  style == 5 ? std::min(6, baseGap + 2) : baseGap;
            bottom = std::clamp(bottom, 1, 9 - gap);
            // новый кусок начинается на доле: тянем прямой проход до неё
            while (part > 0 && time < stop && std::fmod(t0 + time - offset + 100 * beatTime, beatTime) > BLOCK / unitsPerSec(speed)) {
                for (int r = 0; r < 10; r++)
                    if (r < bottom || r >= bottom + gap) cell(1, 0, r);
                x += BLOCK;
                time += BLOCK / unitsPerSec(speed);
            }
            // смена режима между кусками
            if (part > 0) {
                // скорость растёт по ходу уровня
                double progress = time / total;
                int target = 201;
                if (diff >= 6 && progress > 0.3) target = 202;
                if (diff >= 8 && progress > 0.65) target = 203;
                if (target != speed) {
                    speed = target;
                    gate(speed, bottom, gap);
                }
                // мини на спаме, обычный размер на шипах
                bool wantMini = diff >= 7 && style != 5 && (style == 1 || rand(0, 2) == 0);
                if (wantMini != mini) {
                    mini = wantMini;
                    gate(mini ? 101 : 99, bottom, gap);
                }
                if (diff >= 5 && rand(0, diff >= 9 ? 1 : 2) == 0) {
                    flipped = !flipped;
                    gate(flipped ? 11 : 10, bottom, gap);
                }
            }
            int step = style == 4 ? (diff >= 5 ? 2 : 3) : levelInfo(diff).step + rand(0, 1);
            int columns = rand(8, 22);
            for (int c = 0; c < columns && time < stop; c++) {
                // сначала решаем, сдвигается ли проход в этой колонке
                int move = 0;
                if (style != 1 && style != 5 && c % step == step - 1) {
                    bool turn = style == 0 ? rand(0, 2) == 0 : style == 3 ? (c / step) % 2 == 1 : false;
                    if (turn || bottom + dir < 1 || bottom + dir > 9 - gap) dir = -dir;
                    if (bottom + dir >= 1 && bottom + dir <= 9 - gap) move = dir;
                }
                int floor = move < 0 ? bottom - 1 : bottom;    // ряд наклона снизу
                int roof = bottom + gap + (move < 0 ? -1 : 0); // ряд наклона сверху
                for (int r = 0; r < floor; r++) cell(1, 0, r);
                for (int r = roof + (move ? 1 : 0); r < 10; r++) cell(1, 0, r);
                if (move) {
                    slope(floor, move < 0, false);
                    slope(roof, move > 0, true);
                }
                // шипы по очереди снизу и сверху
                if (style == 5 && c % 5 == 3) {
                    if ((c / 5) % 2 == 0) cell(8, 0, bottom);
                    else cell(8, 0, bottom + gap - 1, true);
                }
                x += BLOCK;
                time += BLOCK / unitsPerSec(speed);
                bottom += move;
            }
        }
        // вернуть всё к обычному перед кубом
        if (speed != 201) gate(201, bottom, gap);
        if (mini) gate(99, bottom, gap);
        if (flipped) gate(10, bottom, gap);
        x += 3 * BLOCK;
        cubeExit();
        time += 13 * BLOCK / SPEED;
    }

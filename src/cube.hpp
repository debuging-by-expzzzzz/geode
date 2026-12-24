// часть структуры LayoutGen, подключается из layout.hpp
    // Возвращает ширину препятствия в клетках
    int cubePattern() {
        std::vector<int> ids;
        if (spikes) ids.push_back(0);
        if (platforms) { ids.push_back(1); ids.push_back(3); }
        if (pads) ids.push_back(2);
        if (orbs && diff > 2) ids.push_back(4);
        if (spikes && platforms) { ids.push_back(5); ids.push_back(6); }
        if (pads && spikes) ids.push_back(7);
        if (diff >= 3 && spikes) ids.push_back(9);
        if (diff >= 3 && spikes && platforms) { ids.push_back(8); ids.push_back(10); }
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
                int low = levelInfo(diff).minSpikes;
                int n = rand(low, levelInfo(diff).maxSpikes);
                minRest = 2;
                for (int i = 0; i < n; i++) cell(8, i, 0);
                return n;
            }
            case 1: { // платформа
                int len = rand(3, 8);
                minRest = 3;
                for (int i = 0; i < len; i++) cell(1, i, 0);
                return len;
            }
            case 2: { // жёлтый пад через шипы
                minRest = 2;
                add(35, x, 2);
                int last = rand(3, 4);
                for (int i = 2; i <= last; i++) cell(8, i, 0);
                return 8;
            }
            case 3: { // ступеньки
                minRest = 4;
                int a = rand(2, 4), b = rand(2, 4);
                for (int i = 0; i < a; i++) cell(1, i, 0);
                for (int i = a + 2; i < a + 2 + b; i++) { cell(1, i, 0); cell(1, i, 1); }
                return a + 2 + b;
            }
            case 5: { // островки над шипами
                minRest = 4;
                int islands = rand(2, diff > 5 ? 4 : 3);
                int col = 0;
                for (int k = 0; k < islands; k++) {
                    int w = rand(2, 3);
                    for (int i = 0; i < w; i++) cell(1, col + i, 0);
                    col += w;
                    if (k + 1 < islands) { cell(8, col++, 0); cell(8, col++, 0); }
                }
                return col;
            }
            case 6: { // шип на длинной платформе
                minRest = 4;
                int len = rand(8, 11);
                for (int i = 0; i < len; i++) cell(1, i, 0);
                cell(8, rand(4, len - 3), 1);
                return len;
            }
            case 7: { // розовый пад через шип
                minRest = 3;
                add(140, x, 2);
                cell(8, 2, 0);
                return 5;
            }
            case 8: { // столбы всё выше, между ними шипы
                minRest = 4;
                int steps = rand(2, 3);
                int col = 0;
                for (int k = 0; k < steps; k++) {
                    int w = rand(2, 3);
                    for (int i = 0; i < w; i++)
                        for (int r = 0; r <= k; r++) cell(1, col + i, r);
                    col += w;
                    if (k + 1 < steps) { cell(8, col++, 0); cell(8, col++, 0); }
                }
                return col;
            }
            case 9: { // серия прыжков через шипы
                minRest = 2;
                int col = 0, groups = rand(2, diff > 6 ? 4 : 3);
                for (int g = 0; g < groups; g++) {
                    int n = rand(2, diff > 4 ? 3 : 2);
                    for (int i = 0; i < n; i++) cell(8, col++, 0);
                    if (g + 1 < groups) col += 3;
                }
                return col;
            }
            case 10: { // два шипа на длинной платформе
                minRest = 4;
                int second = rand(10, 12);
                int len = second + rand(3, 6);
                for (int i = 0; i < len; i++) cell(1, i, 0);
                cell(8, 5, 1);
                cell(8, second, 1);
                return len;
            }
            default: { // жёлтый орб над шипами
                minRest = 2;
                for (int i = 2; i <= 6; i++) cell(8, i, 0);
                cell(36, 4, 1);
                return 10;
            }
        }
    }

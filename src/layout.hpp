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

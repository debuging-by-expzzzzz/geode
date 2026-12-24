#pragma once
#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

struct Config {
    int length = 30, bpm = 130, difficulty = 6, height = 0, offset = 0;
    unsigned long long seed = 0; // 0 = случайный
    bool wave = true, cube = true, spikes = true, orbs = false, pads = false, platforms = true;
};

// Разбор промпта по ключевым словам (английский или транслит)
inline Config parsePrompt(std::string text, Config c) {
    for (auto& ch : text)
        ch = std::isalnum((unsigned char)ch) ? (char)std::tolower((unsigned char)ch) : ' ';
    std::istringstream in(text);
    std::vector<std::string> w;
    for (std::string s; in >> s;) w.push_back(s);

    auto starts = [](std::string const& s, char const* p) { return s.rfind(p, 0) == 0; };
    auto isNumber = [](std::string const& s) {
        return !s.empty() && s.size() < 5 && std::all_of(s.begin(), s.end(), [](unsigned char d) { return std::isdigit(d); });
    };

    for (size_t i = 0; i < w.size(); i++) {
        auto const& s = w[i];
        std::string prev = i ? w[i - 1] : "";
        std::string next = i + 1 < w.size() ? w[i + 1] : "";
        bool on = !(prev == "no" || prev == "bez");
        bool only = prev == "only" || prev == "tolko";
        // число после слова или перед ним: "height 3" / "3 height"
        int num = isNumber(next) ? std::stoi(next) : isNumber(prev) ? std::stoi(prev) : -1;

        // "seed 123456789012" повторяет конкретный лэйаут
        if (s == "seed" && !next.empty() && next.size() <= 13 &&
            std::all_of(next.begin(), next.end(), [](unsigned char d) { return std::isdigit(d); }))
            c.seed = std::stoull(next);

        if (starts(s, "wave") || starts(s, "veiv") || starts(s, "vejv")) {
            c.wave = on;
            if (only) c.cube = false;
        } else if (starts(s, "cube") || starts(s, "kub")) {
            c.cube = on;
            if (only) c.wave = false;
        } else if (starts(s, "spike") || starts(s, "ship") || starts(s, "ship")) {
            if (starts(s, "spike") || starts(s, "shipi") || starts(s, "shipov")) c.spikes = on;
        } else if (starts(s, "orb")) c.orbs = on;
        else if (starts(s, "pad")) c.pads = on;
        else if (starts(s, "platform") || starts(s, "block") || starts(s, "blok")) c.platforms = on;
        else if (s == "demon" || s == "demona") {
            // "easy demon", "extreme demon" и т.д.; просто "demon" = easy demon
            if (prev == "medium" || starts(prev, "sredn")) c.difficulty = 7;
            else if (prev == "hard" || starts(prev, "slozh")) c.difficulty = 8;
            else if (prev == "insane") c.difficulty = 9;
            else if (prev == "extreme" || starts(prev, "ekstr")) c.difficulty = 10;
            else c.difficulty = 6;
        }
        else if (s == "easy" || s == "izi" || starts(s, "legk")) c.difficulty = 1;
        else if (s == "normal" || s == "medium" || starts(s, "sredn")) c.difficulty = 2;
        else if (s == "hard" || starts(s, "slozh")) c.difficulty = 3;
        else if (s == "harder") c.difficulty = 4;
        else if (s == "insane") c.difficulty = 5;
        else if (s == "extreme" || starts(s, "ekstr")) c.difficulty = 10;
        else if ((starts(s, "height") || starts(s, "vysot") || s == "gap") && num >= 0) c.height = std::clamp(num, 2, 6);
        else if ((starts(s, "sec") || starts(s, "sek") || starts(s, "length") || starts(s, "dlin")) && num >= 0) c.length = std::clamp(num, 10, 180);
        else if (s == "offset" && num >= 0) c.offset = std::clamp(num, 0, 5000);
        else if (s == "bpm" && num >= 0) c.bpm = std::clamp(num, 60, 220);
    }
    if (!c.wave && !c.cube) c.cube = true;
    return c;
}

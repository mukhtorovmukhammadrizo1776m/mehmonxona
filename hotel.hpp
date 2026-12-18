#pragma once

#include <stdexcept>
#include <string>

constexpr int birinchiXona = 101;
constexpr int xonalarSoni = 8;

struct Xona {
    int raqam;
    int narx;
    std::string mehmon;
};

using Xonalar = Xona[xonalarSoni];

inline void xonalarniTayyorla(Xonalar& xonalar) {
    for (int i = 0; i < xonalarSoni; ++i) {
        xonalar[i] = {birinchiXona + i, i < 4 ? 200000 : 350000, {}};
    }
}

inline Xona& xonaTop(Xonalar& xonalar, long long raqam) {
    if (raqam < birinchiXona || raqam >= birinchiXona + xonalarSoni) {
        throw std::runtime_error("Bunday xona yo'q!");
    }
    return xonalar[raqam - birinchiXona];
}

inline void xonaniBandQil(Xona& xona, const std::string& ism) {
    if (!xona.mehmon.empty()) {
        throw std::runtime_error("Bu xona allaqachon band!");
    }
    if (ism.find_first_not_of(" \t\r\n\f\v") == std::string::npos) {
        throw std::invalid_argument("Mehmon ismini kiriting!");
    }
    xona.mehmon = ism;
}

inline void xonaniBoshat(Xona& xona) {
    if (xona.mehmon.empty()) {
        throw std::runtime_error("Bu xona zaten bo'sh!");
    }
    xona.mehmon.clear();
}

struct Hisobot {
    int bandSoni = 0;
    int jami = 0;
};

inline Hisobot hisobla(const Xonalar& xonalar) {
    Hisobot hisobot;
    for (const Xona& xona : xonalar) {
        if (!xona.mehmon.empty()) {
            ++hisobot.bandSoni;
            hisobot.jami += xona.narx;
        }
    }
    return hisobot;
}

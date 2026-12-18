#include "hotel.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

struct KiritishTugadi {};

std::string qatorOqi() {
    std::string qator;
    if (!std::getline(std::cin, qator)) {
        throw KiritishTugadi{};
    }
    return qator;
}

long long sonOqi() {
    const std::string qator = qatorOqi();
    const char* boshlanish = qator.c_str();
    char* oxiri = nullptr;
    const long long son = std::strtoll(boshlanish, &oxiri, 10);

    if (oxiri == boshlanish ||
        qator.find_first_not_of(" \t\r\n\f\v", oxiri - boshlanish) != std::string::npos) {
        throw std::runtime_error("Son kiriting!");
    }
    return son;
}

void menyu() {
    std::cout << "\n=== Mehmonxona boshqaruvi ===\n"
              << "1. Xonalar ro'yxati\n"
              << "2. Band qilish\n"
              << "3. Bo'shatish\n"
              << "4. Bir kecha daromadi\n"
              << "0. Chiqish\n"
              << "Tanlov:\n";
}

void royxat(const Xonalar& xonalar) {
    for (const Xona& xona : xonalar) {
        std::cout << "Xona " << xona.raqam << " | " << xona.narx << " so'm/kecha | ";
        if (xona.mehmon.empty()) {
            std::cout << "BO'SH\n";
        } else {
            std::cout << "Band: " << xona.mehmon << '\n';
        }
    }
}

void band(Xonalar& xonalar) {
    std::cout << "Xona raqami:\n";
    Xona& xona = xonaTop(xonalar, sonOqi());

    std::cout << "Mehmon ismi:\n";
    xonaniBandQil(xona, qatorOqi());
    std::cout << "Xona band qilindi.\n";
}

void bosh(Xonalar& xonalar) {
    std::cout << "Xona raqami:\n";
    Xona& xona = xonaTop(xonalar, sonOqi());
    xonaniBoshat(xona);
    std::cout << "Xona bo'shatildi.\n";
}

void daromad(const Xonalar& xonalar) {
    const Hisobot hisobot = hisobla(xonalar);
    std::cout << "Band xonalar: " << hisobot.bandSoni << '/' << xonalarSoni << '\n'
              << "Bir kecha daromadi: " << hisobot.jami << " so'm\n";
}

int main() {
    Xonalar xonalar;
    xonalarniTayyorla(xonalar);

    while (true) {
        try {
            menyu();
            const long long tanlov = sonOqi();
            switch (tanlov) {
                case 0: return 0;
                case 1: royxat(xonalar); break;
                case 2: band(xonalar); break;
                case 3: bosh(xonalar); break;
                case 4: daromad(xonalar); break;
                default: throw std::runtime_error("Son 0 dan 4 gacha bo'lishi kerak!");
            }
        } catch (const KiritishTugadi&) {
            return 0;
        } catch (const std::exception& xato) {
            std::cout << "Xato: " << xato.what() << '\n';
        }
    }
}

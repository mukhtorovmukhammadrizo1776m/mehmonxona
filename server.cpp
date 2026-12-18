#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>

#include "hotel.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string_view>

struct Sorov {
    std::string usul;
    std::string yol;
    std::string host;
    std::string origin;
    std::string tana;
    bool mehmonxonaAmali = false;
};

bool butunSon(std::string_view matn, int& son) {
    if (matn.empty()) {
        return false;
    }
    const auto oxiri = matn.data() + matn.size();
    const auto natija = std::from_chars(matn.data(), oxiri, son);
    return natija.ec == std::errc{} && natija.ptr == oxiri;
}

std::string tozala(std::string_view matn) {
    constexpr std::string_view joy = " \t\r\n";
    const auto bosh = matn.find_first_not_of(joy);
    if (bosh == std::string_view::npos) {
        return {};
    }
    return std::string(matn.substr(bosh, matn.find_last_not_of(joy) - bosh + 1));
}

bool sorovOqi(SOCKET mijoz, Sorov& sorov) {
    constexpr std::size_t sarlavhaLimiti = 16 * 1024;
    constexpr int tanaLimiti = 1024;
    char qism[2048];
    std::string matn;
    std::size_t ajratkich;
    while ((ajratkich = matn.find("\r\n\r\n")) == std::string::npos) {
        const int hajm = recv(mijoz, qism, sizeof(qism), 0);
        if (hajm <= 0) {
            return false;
        }
        matn.append(qism, hajm);
        if (matn.size() > sarlavhaLimiti) {
            return false;
        }
    }

    std::istringstream sarlavha(matn.substr(0, ajratkich));
    std::string qator;
    std::getline(sarlavha, qator);
    std::istringstream birinchi(qator);
    std::string versiya;
    if (!(birinchi >> sorov.usul >> sorov.yol >> versiya) ||
        (versiya != "HTTP/1.1" && versiya != "HTTP/1.0")) {
        return false;
    }

    int uzunlik = 0;
    bool uzunlikBor = false;
    while (std::getline(sarlavha, qator)) {
        const auto ikkiNuqta = qator.find(':');
        if (ikkiNuqta == std::string::npos) {
            return false;
        }
        std::string nom = qator.substr(0, ikkiNuqta);
        std::transform(nom.begin(), nom.end(), nom.begin(),
                       [](unsigned char c) { return std::tolower(c); });
        const std::string qiymat = tozala(std::string_view(qator).substr(ikkiNuqta + 1));
        if (nom == "transfer-encoding") {
            return false;
        }
        if (nom == "content-length") {
            if (uzunlikBor || !butunSon(qiymat, uzunlik) || uzunlik < 0 || uzunlik > tanaLimiti) {
                return false;
            }
            uzunlikBor = true;
        }
        if (nom == "host") sorov.host = qiymat;
        if (nom == "origin") sorov.origin = qiymat;
        if (nom == "x-hotel-action") sorov.mehmonxonaAmali = qiymat == "1";
    }

    const std::size_t tanaBoshlanishi = ajratkich + 4;
    while (matn.size() - tanaBoshlanishi < static_cast<std::size_t>(uzunlik)) {
        const int hajm = recv(mijoz, qism, sizeof(qism), 0);
        if (hajm <= 0) {
            return false;
        }
        matn.append(qism, hajm);
    }
    sorov.tana = matn.substr(tanaBoshlanishi, uzunlik);
    return true;
}

void yoz(SOCKET mijoz, std::string_view matn) {
    while (!matn.empty()) {
        const int hajm = send(mijoz, matn.data(), static_cast<int>(matn.size()), 0);
        if (hajm <= 0) return;
        matn.remove_prefix(hajm);
    }
}

void javob(SOCKET mijoz, std::string_view holat, std::string_view tur, std::string_view tana) {
    std::ostringstream sarlavha;
    sarlavha << "HTTP/1.1 " << holat << "\r\n"
             << "Content-Type: " << tur;
    if (tur != "image/jpeg" && tur != "audio/mpeg") sarlavha << "; charset=utf-8";
    sarlavha << "\r\n"
             << "Content-Length: " << tana.size() << "\r\n"
             << "Cache-Control: no-store\r\nConnection: close\r\n"
             << "X-Content-Type-Options: nosniff\r\n"
             << "Content-Security-Policy: default-src 'self'; frame-ancestors 'none'; base-uri 'none'\r\n\r\n";
    yoz(mijoz, sarlavha.str());
    yoz(mijoz, tana);
}

std::string jsonMatn(std::string_view matn) {
    constexpr char hex[] = "0123456789abcdef";
    std::string natija = "\"";
    for (unsigned char c : matn) {
        if (c == '"' || c == '\\') {
            natija += '\\';
            natija += static_cast<char>(c);
        } else if (c < 32) {
            natija += "\\u00";
            natija += hex[c >> 4];
            natija += hex[c & 15];
        } else {
            natija += static_cast<char>(c);
        }
    }
    return natija + '"';
}

void xato(SOCKET mijoz, std::string_view holat, std::string_view matn) {
    javob(mijoz, holat, "application/json", "{\"error\":" + jsonMatn(matn) + '}');
}

std::string holatJson(const Xonalar& xonalar) {
    const Hisobot hisobot = hisobla(xonalar);
    std::ostringstream json;
    json << "{\"occupied\":" << hisobot.bandSoni << ",\"revenue\":" << hisobot.jami
         << ",\"rooms\":[";
    for (const Xona& xona : xonalar) {
        if (xona.raqam != birinchiXona) json << ',';
        json << "{\"number\":" << xona.raqam << ",\"rate\":" << xona.narx
             << ",\"guest\":" << jsonMatn(xona.mehmon) << '}';
    }
    json << "]}";
    return json.str();
}

void faylJavobi(SOCKET mijoz, const std::filesystem::path& fayl, std::string_view tur) {
    std::ifstream oqim(fayl, std::ios::binary);
    if (!oqim) {
        xato(mijoz, "500 Internal Server Error", "Veb-sayt fayli topilmadi.");
        return;
    }
    const std::string matn((std::istreambuf_iterator<char>(oqim)), {});
    javob(mijoz, "200 OK", tur, matn);
}

void apiAmal(SOCKET mijoz, const Sorov& sorov, Xonalar& xonalar) {
    if (!sorov.mehmonxonaAmali ||
        (!sorov.origin.empty() && sorov.origin != "http://" + sorov.host)) {
        xato(mijoz, "403 Forbidden", "So'rovga ruxsat berilmadi.");
        return;
    }

    const auto yangiQator = sorov.tana.find('\n');
    int xonaRaqami = 0;
    if (!butunSon(std::string_view(sorov.tana).substr(0, yangiQator), xonaRaqami) ||
        xonaRaqami < birinchiXona || xonaRaqami >= birinchiXona + xonalarSoni) {
        xato(mijoz, "404 Not Found", "Bunday xona yo'q!");
        return;
    }

    try {
        Xona& xona = xonaTop(xonalar, xonaRaqami);
        if (sorov.yol == "/api/book") {
            const std::string ism = yangiQator == std::string::npos
                ? "" : tozala(std::string_view(sorov.tana).substr(yangiQator + 1));
            if (ism.size() > 320 || std::any_of(ism.begin(), ism.end(), [](unsigned char c) {
                    return c < 32 || c == 127;
                }) || (!ism.empty() && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                    ism.data(), static_cast<int>(ism.size()), nullptr, 0) == 0)) {
                throw std::invalid_argument("Mehmon ismini tekshiring.");
            }
            xonaniBandQil(xona, ism);
        } else {
            xonaniBoshat(xona);
        }
        javob(mijoz, "200 OK", "application/json", holatJson(xonalar));
    } catch (const std::invalid_argument& muammo) {
        xato(mijoz, "400 Bad Request", muammo.what());
    } catch (const std::runtime_error& muammo) {
        xato(mijoz, "409 Conflict", muammo.what());
    }
}

void xizmat(SOCKET mijoz, Xonalar& xonalar, const std::filesystem::path& veb, int port) {
    Sorov sorov;
    if (!sorovOqi(mijoz, sorov)) {
        xato(mijoz, "400 Bad Request", "So'rovni o'qib bo'lmadi.");
        return;
    }
    const std::string portQismi = ':' + std::to_string(port);
    if (sorov.host != "127.0.0.1" + portQismi && sorov.host != "localhost" + portQismi) {
        xato(mijoz, "403 Forbidden", "Mahalliy manzildan foydalaning.");
        return;
    }

    if (sorov.usul == "GET" && sorov.yol == "/") {
        faylJavobi(mijoz, veb / "index.html", "text/html");
    } else if (sorov.usul == "GET" && sorov.yol == "/styles.css") {
        faylJavobi(mijoz, veb / "styles.css", "text/css");
    } else if (sorov.usul == "GET" && sorov.yol == "/app.js") {
        faylJavobi(mijoz, veb / "app.js", "text/javascript");
    } else if (sorov.usul == "GET" && sorov.yol == "/winter-hotel.jpg") {
        faylJavobi(mijoz, veb / "winter-hotel.jpg", "image/jpeg");
    } else if (sorov.usul == "GET" && sorov.yol == "/winter-city.jpg") {
        faylJavobi(mijoz, veb / "winter-city.jpg", "image/jpeg");
    } else if (sorov.usul == "GET" && sorov.yol == "/jingle-bells.mp3") {
        faylJavobi(mijoz, veb / "jingle-bells.mp3", "audio/mpeg");
    } else if (sorov.usul == "GET" && sorov.yol == "/api/hotel") {
        javob(mijoz, "200 OK", "application/json", holatJson(xonalar));
    } else if (sorov.usul == "POST" && (sorov.yol == "/api/book" || sorov.yol == "/api/checkout")) {
        apiAmal(mijoz, sorov, xonalar);
    } else {
        xato(mijoz, "404 Not Found", "Sahifa topilmadi.");
    }
}

int main(int argc, char* argv[]) {
    int port = 8787;
    const bool brauzerniOch = argc == 2 && std::string_view(argv[1]) == "--open";
    if (argc > 2 || (argc == 2 && !brauzerniOch &&
        (!butunSon(argv[1], port) || port < 1024 || port > 65535))) {
        std::cerr << "Foydalanish: mehmonxona-web.exe [--open yoki 1024-65535]\n";
        return 1;
    }

    wchar_t dasturYoli[32768];
    const DWORD uzunlik = GetModuleFileNameW(nullptr, dasturYoli, 32768);
    if (uzunlik == 0 || uzunlik >= 32768) return 1;
    const auto veb = std::filesystem::path(dasturYoli).parent_path() / "web";

    WSADATA windowsSockets;
    if (WSAStartup(MAKEWORD(2, 2), &windowsSockets) != 0) {
        std::cerr << "Winsock ishga tushmadi.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in manzil{};
    manzil.sin_family = AF_INET;
    manzil.sin_port = htons(static_cast<u_short>(port));
    manzil.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    const BOOL maxsusManzil = TRUE;
    if (server == INVALID_SOCKET ||
        setsockopt(server, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
                   reinterpret_cast<const char*>(&maxsusManzil), sizeof(maxsusManzil)) != 0 ||
        bind(server, reinterpret_cast<const sockaddr*>(&manzil), sizeof(manzil)) != 0 ||
        listen(server, SOMAXCONN) != 0) {
        std::cerr << "Server porti ochilmadi: " << port << '\n';
        if (server != INVALID_SOCKET) closesocket(server);
        WSACleanup();
        return 1;
    }

    Xonalar xonalar;
    xonalarniTayyorla(xonalar);
    xonaTop(xonalar, 107).narx = 1500000;
    xonaTop(xonalar, 108).narx = 1500000;
    const std::wstring url = L"http://127.0.0.1:" + std::to_wstring(port);
    std::cout << "Mehmonxona: http://127.0.0.1:" << port << "\nTo'xtatish: Ctrl+C\n" << std::flush;
    if (brauzerniOch) {
        ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
    while (true) {
        const SOCKET mijoz = accept(server, nullptr, nullptr);
        if (mijoz == INVALID_SOCKET) break;
        const DWORD kutish = 2500;
        setsockopt(mijoz, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&kutish), sizeof(kutish));
        setsockopt(mijoz, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&kutish), sizeof(kutish));
        xizmat(mijoz, xonalar, veb, port);
        closesocket(mijoz);
    }
    closesocket(server);
    WSACleanup();
    return 0;
}

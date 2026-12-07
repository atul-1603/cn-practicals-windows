#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

std::string mod2_div(std::string dividend, const std::string& divisor) {
    int pick = static_cast<int>(divisor.size());
    std::string tmp = dividend.substr(0, pick);
    int n = static_cast<int>(dividend.size());

    while (pick <= n) {
        if (tmp[0] == '1') {
            for (size_t i = 0; i < divisor.size(); ++i)
                tmp[i] = (tmp[i] == divisor[i]) ? '0' : '1';
        }
        tmp.erase(0, 1);
        if (pick < n) tmp.push_back(dividend[pick]);
        ++pick;
    }
    return tmp;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9005);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, 1);
    std::cout << "CRC Receiver listening on port 9005...\n";

    SOCKET peer = accept(srv, nullptr, nullptr);
    closesocket(srv);

    char buf[1024]{};
    int len = recv(peer, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
        std::string payload(buf, len);
        size_t sep = payload.find('|');
        std::string frame = payload.substr(0, sep);
        std::string poly = payload.substr(sep + 1);

        std::string rem = mod2_div(frame, poly);
        bool error = (rem.find('1') != std::string::npos);

        std::cout << "Received Frame : " << frame << "\n";
        std::cout << "Generator Poly : " << poly << "\n";
        std::cout << "Syndrome (Rem) : " << rem << "\n";
        std::cout << (error ? "[!] ERROR DETECTED in received frame!\n"
                            : "[OK] Frame is error-free. Data: " + frame.substr(0, frame.size() - (poly.size() - 1)) + "\n");
    }

    closesocket(peer);
    WSACleanup();
    return 0;
}

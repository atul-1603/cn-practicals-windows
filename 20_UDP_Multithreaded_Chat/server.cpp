#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

bool same_peer(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9020);

    bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    std::cout << "UDP Chat Relay Server listening on port 9020...\n";

    std::vector<sockaddr_in> peers;
    char buf[1024]{};

    while (true) {
        sockaddr_in sender{};
        int sender_len = sizeof(sender);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr*>(&sender), &sender_len);
        if (n <= 0) continue;

        bool known = false;
        for (const auto& p : peers) {
            if (same_peer(p, sender)) { known = true; break; }
        }
        if (!known) peers.push_back(sender);

        std::string msg(buf, n);
        std::cout << msg << "\n";

        for (const auto& p : peers) {
            if (!same_peer(p, sender)) {
                sendto(s, msg.data(), static_cast<int>(msg.size()), 0, reinterpret_cast<const sockaddr*>(&p), sizeof(p));
            }
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

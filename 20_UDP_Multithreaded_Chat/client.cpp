#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

void recv_loop(SOCKET s) {
    char buf[1024]{};
    sockaddr_in from{};
    int from_len = sizeof(from);
    while (true) {
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr*>(&from), &from_len);
        if (n <= 0) break;
        std::cout << "\r" << std::string(buf, n) << "\n> " << std::flush;
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = htons(0); // Ephemeral local port
    bind(s, reinterpret_cast<sockaddr*>(&local), sizeof(local));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(9020);
    inet_pton(AF_INET, "127.0.0.1", &srv.sin_addr);

    std::string name;
    std::cout << "Enter your chat name: ";
    std::getline(std::cin, name);

    std::string join_msg = "*** " + name + " joined the UDP chat ***";
    sendto(s, join_msg.data(), static_cast<int>(join_msg.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));

    std::thread(recv_loop, s).detach();

    std::string line;
    std::cout << "> ";
    while (std::getline(std::cin, line)) {
        if (line == "/quit") break;
        std::string full = "[" + name + "]: " + line;
        sendto(s, full.data(), static_cast<int>(full.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));
        std::cout << "> ";
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

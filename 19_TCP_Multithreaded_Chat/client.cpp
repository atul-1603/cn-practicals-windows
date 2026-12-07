#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")

void recv_loop(SOCKET s) {
    char buf[1024]{};
    while (true) {
        int n = recv(s, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        std::cout << "\r" << std::string(buf, n) << "\n> " << std::flush;
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9019);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed.\n";
        return 1;
    }

    std::string name;
    std::cout << "Enter your chat name: ";
    std::getline(std::cin, name);

    std::thread(recv_loop, s).detach();

    std::string line;
    std::cout << "> ";
    while (std::getline(std::cin, line)) {
        if (line == "/quit") break;
        std::string full = "[" + name + "]: " + line;
        send(s, full.data(), static_cast<int>(full.size()), 0);
        std::cout << "> ";
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

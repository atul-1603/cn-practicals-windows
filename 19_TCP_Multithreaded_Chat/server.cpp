#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <algorithm>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

std::vector<SOCKET> clients;
std::mutex mtx;

void broadcast(const std::string& msg, SOCKET sender) {
    std::lock_guard<std::mutex> lock(mtx);
    for (SOCKET c : clients) {
        if (c != sender) {
            send(c, msg.data(), static_cast<int>(msg.size()), 0);
        }
    }
}

void handle_client(SOCKET cli) {
    char buf[1024]{};
    while (true) {
        int n = recv(cli, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        std::string msg(buf, n);
        std::cout << msg << "\n";
        broadcast(msg, cli);
    }

    {
        std::lock_guard<std::mutex> lock(mtx);
        clients.erase(std::remove(clients.begin(), clients.end(), cli), clients.end());
    }
    closesocket(cli);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9019);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, SOMAXCONN);
    std::cout << "TCP Multithreaded Chat Server listening on port 9019...\n";

    while (true) {
        SOCKET cli = accept(srv, nullptr, nullptr);
        if (cli == INVALID_SOCKET) break;
        {
            std::lock_guard<std::mutex> lock(mtx);
            clients.push_back(cli);
        }
        std::thread(handle_client, cli).detach();
    }

    closesocket(srv);
    WSACleanup();
    return 0;
}

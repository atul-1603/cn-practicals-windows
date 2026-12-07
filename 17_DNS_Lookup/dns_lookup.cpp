#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

void url_to_ip(const std::string& host) {
    addrinfo hints{}, *res = nullptr;
    hints.ai_family = AF_UNSPEC; // IPv4 and IPv6
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0) {
        std::cerr << "Forward DNS lookup failed for: " << host << "\n";
        return;
    }

    std::cout << "IP addresses for " << host << ":\n";
    for (addrinfo* p = res; p != nullptr; p = p->ai_next) {
        char ip_str[INET6_ADDRSTRLEN]{};
        if (p->ai_family == AF_INET) {
            auto* ipv4 = reinterpret_cast<sockaddr_in*>(p->ai_addr);
            inet_ntop(AF_INET, &ipv4->sin_addr, ip_str, sizeof(ip_str));
            std::cout << "  [IPv4] " << ip_str << "\n";
        } else if (p->ai_family == AF_INET6) {
            auto* ipv6 = reinterpret_cast<sockaddr_in6*>(p->ai_addr);
            inet_ntop(AF_INET6, &ipv6->sin6_addr, ip_str, sizeof(ip_str));
            std::cout << "  [IPv6] " << ip_str << "\n";
        }
    }
    freeaddrinfo(res);
}

void ip_to_url(const std::string& ip) {
    sockaddr_storage ss{};
    int ss_len = 0;

    auto* sa4 = reinterpret_cast<sockaddr_in*>(&ss);
    auto* sa6 = reinterpret_cast<sockaddr_in6*>(&ss);

    if (inet_pton(AF_INET, ip.c_str(), &sa4->sin_addr) == 1) {
        sa4->sin_family = AF_INET;
        ss_len = sizeof(sockaddr_in);
    } else if (inet_pton(AF_INET6, ip.c_str(), &sa6->sin6_addr) == 1) {
        sa6->sin6_family = AF_INET6;
        ss_len = sizeof(sockaddr_in6);
    } else {
        std::cerr << "Invalid IP address format.\n";
        return;
    }

    char host[NI_MAXHOST]{};
    if (getnameinfo(reinterpret_cast<sockaddr*>(&ss), ss_len, host, sizeof(host), nullptr, 0, NI_NAMEREQD) == 0) {
        std::cout << "Hostname for " << ip << ": " << host << "\n";
    } else {
        std::cerr << "Reverse DNS lookup failed (no PTR record found).\n";
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    int choice = 0;
    std::string input;
    std::cout << "1. URL/Hostname -> IP\n2. IP -> URL/Hostname\nChoose: ";
    std::cin >> choice;
    std::cout << "Enter target: ";
    std::cin >> input;

    if (choice == 1) url_to_ip(input);
    else if (choice == 2) ip_to_url(input);

    WSACleanup();
    return 0;
}

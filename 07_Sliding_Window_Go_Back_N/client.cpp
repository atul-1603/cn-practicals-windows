#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    DWORD timeout_ms = 1200;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(9007);
    inet_pton(AF_INET, "127.0.0.1", &srv.sin_addr);

    const int WINDOW_SIZE = 4;
    const int TOTAL_FRAMES = 7;
    int base = 0, next_seq = 0;

    while (base < TOTAL_FRAMES) {
        while (next_seq < base + WINDOW_SIZE && next_seq < TOTAL_FRAMES) {
            std::string pkt = std::to_string(next_seq) + ":Data_" + std::to_string(next_seq);
            std::cout << "Sending Frame seq=" << next_seq << "\n";
            sendto(s, pkt.data(), static_cast<int>(pkt.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));
            ++next_seq;
        }

        char ack_buf[64]{};
        int srv_len = sizeof(srv);
        int n = recvfrom(s, ack_buf, sizeof(ack_buf) - 1, 0, reinterpret_cast<sockaddr*>(&srv), &srv_len);
        if (n > 0) {
            std::string ack(ack_buf, n);
            int ack_num = std::stoi(ack.substr(4));
            std::cout << "  <- Received cumulative ACK " << ack_num << "\n";
            base = ack_num + 1;
        } else {
            std::cout << "  [Timeout] Go-Back-N retransmitting window from seq=" << base << " to " << (next_seq - 1) << "\n";
            next_seq = base;
        }
    }

    std::string end_msg = "END";
    sendto(s, end_msg.data(), static_cast<int>(end_msg.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));
    closesocket(s);
    WSACleanup();
    return 0;
}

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
    DWORD timeout_ms = 1500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(9006);
    inet_pton(AF_INET, "127.0.0.1", &srv.sin_addr);

    std::vector<std::string> frames = {"Frame_A", "Frame_B", "Frame_C", "Frame_D"};
    int seq = 0;

    for (const auto& data : frames) {
        std::string pkt = std::to_string(seq) + ":" + data;
        while (true) {
            std::cout << "Sending [seq=" << seq << "]: " << data << "\n";
            sendto(s, pkt.data(), static_cast<int>(pkt.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));

            char ack_buf[64]{};
            int srv_len = sizeof(srv);
            int n = recvfrom(s, ack_buf, sizeof(ack_buf) - 1, 0, reinterpret_cast<sockaddr*>(&srv), &srv_len);
            if (n > 0) {
                std::string ack(ack_buf, n);
                if (ack == "ACK:" + std::to_string(seq)) {
                    std::cout << "  <- Received " << ack << "\n";
                    seq = 1 - seq;
                    break;
                }
            } else {
                std::cout << "  [Timeout] Retransmitting seq=" << seq << "...\n";
            }
        }
    }

    std::string end_msg = "END";
    sendto(s, end_msg.data(), static_cast<int>(end_msg.size()), 0, reinterpret_cast<sockaddr*>(&srv), sizeof(srv));
    closesocket(s);
    WSACleanup();
    return 0;
}

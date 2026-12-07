#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9007);
    bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    std::cout << "Go-Back-N Receiver listening on UDP 9007...\n";
    int expected_seq = 0;
    bool drop_seq2_once = true; // Simulate packet 2 loss once

    while (true) {
        char buf[512]{};
        int cli_len = sizeof(cli);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr*>(&cli), &cli_len);
        if (n <= 0) continue;

        std::string pkt(buf, n);
        if (pkt == "END") break;

        size_t sep = pkt.find(':');
        int seq = std::stoi(pkt.substr(0, sep));
        std::string data = pkt.substr(sep + 1);

        if (seq == 2 && drop_seq2_once) {
            std::cout << "[Simulating loss of Frame seq=2]\n";
            drop_seq2_once = false;
            continue;
        }

        if (seq == expected_seq) {
            std::cout << "Accepted Frame seq=" << seq << " (" << data << ") -> Sending cumulative ACK " << seq << "\n";
            std::string ack = "ACK:" + std::to_string(seq);
            sendto(s, ack.data(), static_cast<int>(ack.size()), 0, reinterpret_cast<sockaddr*>(&cli), cli_len);
            ++expected_seq;
        } else {
            std::cout << "Out-of-order Frame seq=" << seq << " discarded (expected " << expected_seq << ")\n";
            if (expected_seq > 0) {
                std::string ack = "ACK:" + std::to_string(expected_seq - 1);
                sendto(s, ack.data(), static_cast<int>(ack.size()), 0, reinterpret_cast<sockaddr*>(&cli), cli_len);
            }
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

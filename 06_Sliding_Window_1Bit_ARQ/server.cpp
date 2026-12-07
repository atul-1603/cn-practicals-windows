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
    addr.sin_port = htons(9006);
    bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    std::cout << "1-Bit ARQ Receiver listening on UDP 9006...\n";
    int expected_seq = 0;
    bool drop_once = true; // Simulate 1 lost ACK so Wireshark shows retransmission

    while (true) {
        char buf[512]{};
        int cli_len = sizeof(cli);
        int n = recvfrom(s, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr*>(&cli), &cli_len);
        if (n <= 0) continue;

        std::string pkt(buf, n);
        if (pkt == "END") break;

        int seq = pkt[0] - '0';
        std::string data = pkt.substr(2);
        std::cout << "Received Frame [seq=" << seq << "]: " << data << "\n";

        if (seq == 1 && drop_once) {
            std::cout << "  [Simulating lost ACK for seq=1]\n";
            drop_once = false;
            continue;
        }

        if (seq == expected_seq) {
            std::cout << "  -> Accepted. Sending ACK " << seq << "\n";
            expected_seq = 1 - expected_seq;
        } else {
            std::cout << "  -> Duplicate frame ignored. Re-sending ACK " << seq << "\n";
        }
        std::string ack = "ACK:" + std::to_string(seq);
        sendto(s, ack.data(), static_cast<int>(ack.size()), 0, reinterpret_cast<sockaddr*>(&cli), cli_len);
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

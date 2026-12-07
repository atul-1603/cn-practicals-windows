#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

#pragma pack(push, 1)
struct UdpPkt {
    uint32_t seq;
    uint16_t data_len;
    uint8_t  type; // 0=START(filename), 1=DATA, 2=END
    char     payload[1024];
};
#pragma pack(pop)

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9013);
    bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    std::cout << "UDP File Receiver listening on port 9013 (Script/Text/Audio/Video)...\n";
    std::ofstream ofs;
    uint32_t expected_seq = 0;
    std::string current_file;

    while (true) {
        UdpPkt pkt{};
        int cli_len = sizeof(cli);
        int n = recvfrom(s, reinterpret_cast<char*>(&pkt), sizeof(pkt), 0, reinterpret_cast<sockaddr*>(&cli), &cli_len);
        if (n <= 0) continue;

        uint32_t seq = ntohl(pkt.seq);
        uint16_t dlen = ntohs(pkt.data_len);

        if (pkt.type == 0) { // START
            current_file = "udp_" + std::string(pkt.payload, dlen);
            ofs.open(current_file, std::ios::binary);
            expected_seq = 1;
            std::cout << "Receiving file: " << current_file << "\n";
        } else if (pkt.type == 1 && seq == expected_seq) { // DATA
            ofs.write(pkt.payload, dlen);
            ++expected_seq;
        } else if (pkt.type == 2) { // END
            ofs.close();
            std::cout << "Completed file: " << current_file << "\n";
        }

        uint32_t net_ack = htonl(seq);
        sendto(s, reinterpret_cast<const char*>(&net_ack), sizeof(net_ack), 0, reinterpret_cast<sockaddr*>(&cli), cli_len);
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

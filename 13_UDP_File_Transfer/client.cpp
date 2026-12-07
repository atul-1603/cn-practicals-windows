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

bool send_with_ack(SOCKET s, const sockaddr_in& srv, const UdpPkt& pkt, uint32_t seq_host) {
    int pkt_bytes = static_cast<int>(sizeof(UdpPkt) - sizeof(pkt.payload) + ntohs(pkt.data_len));
    while (true) {
        sendto(s, reinterpret_cast<const char*>(&pkt), pkt_bytes, 0, reinterpret_cast<const sockaddr*>(&srv), sizeof(srv));
        uint32_t net_ack = 0;
        sockaddr_in from{};
        int from_len = sizeof(from);
        int n = recvfrom(s, reinterpret_cast<char*>(&net_ack), sizeof(net_ack), 0, reinterpret_cast<sockaddr*>(&from), &from_len);
        if (n == sizeof(net_ack) && ntohl(net_ack) == seq_host) return true;
    }
}

void send_file_udp(SOCKET s, const sockaddr_in& srv, const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) { std::cerr << "Cannot open: " << path << "\n"; return; }

    size_t slash = path.find_last_of("\\/");
    std::string fname = (slash == std::string::npos) ? path : path.substr(slash + 1);

    uint32_t seq = 0;
    UdpPkt start{};
    start.seq = htonl(seq);
    start.data_len = htons(static_cast<uint16_t>(fname.size()));
    start.type = 0;
    std::memcpy(start.payload, fname.data(), fname.size());
    send_with_ack(s, srv, start, seq++);

    while (ifs) {
        UdpPkt data{};
        ifs.read(data.payload, sizeof(data.payload));
        std::streamsize read_bytes = ifs.gcount();
        if (read_bytes <= 0) break;
        data.seq = htonl(seq);
        data.data_len = htons(static_cast<uint16_t>(read_bytes));
        data.type = 1;
        send_with_ack(s, srv, data, seq++);
    }

    UdpPkt end_pkt{};
    end_pkt.seq = htonl(seq);
    end_pkt.data_len = 0;
    end_pkt.type = 2;
    send_with_ack(s, srv, end_pkt, seq);
    std::cout << "Sent via UDP: " << fname << "\n";
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    DWORD timeout_ms = 500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(9013);
    inet_pton(AF_INET, "127.0.0.1", &srv.sin_addr);

    const char* labels[4] = {"Script (.py/.bat)", "Text (.txt)", "Audio (.mp3/.wav)", "Video (.mp4)"};
    for (int i = 0; i < 4; ++i) {
        std::string path;
        std::cout << "Enter " << labels[i] << " file path: ";
        std::cin >> path;
        send_file_udp(s, srv, path);
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

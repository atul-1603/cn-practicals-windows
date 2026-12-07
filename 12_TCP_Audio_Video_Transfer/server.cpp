#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

bool recv_all(SOCKET s, void* buf, int len) {
    char* p = static_cast<char*>(buf);
    while (len > 0) {
        int n = recv(s, p, len, 0);
        if (n <= 0) return false;
        p += n; len -= n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9012);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, 1);
    std::cout << "Media Receiver Server listening on port 9012...\n";

    SOCKET peer = accept(srv, nullptr, nullptr);
    closesocket(srv);

    while (true) {
        uint32_t net_name_len = 0;
        if (!recv_all(peer, &net_name_len, sizeof(net_name_len))) break;
        uint32_t name_len = ntohl(net_name_len);
        if (name_len == 0) break;

        std::string filename(name_len, '\0');
        recv_all(peer, filename.data(), static_cast<int>(name_len));

        uint64_t net_size = 0;
        recv_all(peer, &net_size, sizeof(net_size));
        uint64_t size = ntohll(net_size);

        std::string out_name = "received_" + filename;
        std::ofstream ofs(out_name, std::ios::binary);
        std::vector<char> buf(65536);
        uint64_t rem = size;

        while (rem > 0) {
            int chunk = static_cast<int>(rem < buf.size() ? rem : buf.size());
            recv_all(peer, buf.data(), chunk);
            ofs.write(buf.data(), chunk);
            rem -= static_cast<uint64_t>(chunk);
        }
        std::cout << "Saved media file: " << out_name << " (" << size << " bytes)\n";
    }

    closesocket(peer);
    WSACleanup();
    return 0;
}

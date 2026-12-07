#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

bool send_all(SOCKET s, const void* buf, int len) {
    const char* p = static_cast<const char*>(buf);
    while (len > 0) {
        int n = send(s, p, len, 0);
        if (n <= 0) return false;
        p += n; len -= n;
    }
    return true;
}

void transfer_media(SOCKET s, const std::string& path) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) { std::cerr << "Failed to open: " << path << "\n"; return; }

    uint64_t size = static_cast<uint64_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);

    size_t slash = path.find_last_of("\\/");
    std::string fname = (slash == std::string::npos) ? path : path.substr(slash + 1);

    uint32_t net_name_len = htonl(static_cast<uint32_t>(fname.size()));
    uint64_t net_size = htonll(size);

    send_all(s, &net_name_len, sizeof(net_name_len));
    send_all(s, fname.data(), static_cast<int>(fname.size()));
    send_all(s, &net_size, sizeof(net_size));

    std::vector<char> buf(65536);
    uint64_t rem = size;
    while (rem > 0) {
        int chunk = static_cast<int>(rem < buf.size() ? rem : buf.size());
        ifs.read(buf.data(), chunk);
        send_all(s, buf.data(), chunk);
        rem -= static_cast<uint64_t>(chunk);
    }
    std::cout << "Transferred: " << fname << " (" << size << " bytes)\n";
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9012);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed.\n";
        return 1;
    }

    std::string audio_path, video_path;
    std::cout << "Enter Audio file path (e.g. sample.mp3): ";
    std::cin >> audio_path;
    transfer_media(s, audio_path);

    std::cout << "Enter Video file path (e.g. sample.mp4): ";
    std::cin >> video_path;
    transfer_media(s, video_path);

    uint32_t end_signal = 0;
    send_all(s, &end_signal, sizeof(end_signal));

    closesocket(s);
    WSACleanup();
    return 0;
}

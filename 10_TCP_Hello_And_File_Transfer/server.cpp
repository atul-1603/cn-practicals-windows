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

bool recv_all(SOCKET s, void* buf, int len) {
    char* p = static_cast<char*>(buf);
    while (len > 0) {
        int n = recv(s, p, len, 0);
        if (n <= 0) return false;
        p += n; len -= n;
    }
    return true;
}

bool send_line(SOCKET s, const std::string& line) {
    std::string out = line + "\n";
    return send_all(s, out.data(), static_cast<int>(out.size()));
}

bool recv_line(SOCKET s, std::string& out) {
    out.clear();
    char ch = 0;
    while (recv(s, &ch, 1, 0) > 0) {
        if (ch == '\n') return true;
        if (ch != '\r') out.push_back(ch);
    }
    return false;
}

void send_file(SOCKET s, const std::string& path) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) { std::cerr << "Cannot open " << path << "\n"; return; }
    uint64_t size = static_cast<uint64_t>(ifs.tellg());
    ifs.seekg(0, std::ios::beg);
    uint64_t net_size = htonll(size);

    send_line(s, "FILE");
    send_all(s, &net_size, sizeof(net_size));
    std::vector<char> buf(65536);
    while (size > 0) {
        int chunk = static_cast<int>(size < buf.size() ? size : buf.size());
        ifs.read(buf.data(), chunk);
        send_all(s, buf.data(), chunk);
        size -= static_cast<uint64_t>(chunk);
    }
    std::cout << "Sent file: " << path << "\n";
}

void recv_file(SOCKET s, const std::string& out_path) {
    uint64_t net_size = 0;
    recv_all(s, &net_size, sizeof(net_size));
    uint64_t size = ntohll(net_size);

    std::ofstream ofs(out_path, std::ios::binary);
    std::vector<char> buf(65536);
    while (size > 0) {
        int chunk = static_cast<int>(size < buf.size() ? size : buf.size());
        recv_all(s, buf.data(), chunk);
        ofs.write(buf.data(), chunk);
        size -= static_cast<uint64_t>(chunk);
    }
    std::cout << "Saved file: " << out_path << "\n";
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9010);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, 1);
    std::cout << "TCP Server listening on port 9010...\n";

    SOCKET peer = accept(srv, nullptr, nullptr);
    closesocket(srv);

    // (a) Say Hello
    send_line(peer, "Hello from Server!");
    std::string msg;
    if (recv_line(peer, msg)) std::cout << "Client: " << msg << "\n";

    // (b) File Transfer
    std::cout << "Commands: SEND <path> | RECV <out_path> | QUIT\n";
    std::string cmd, arg;
    while (std::cin >> cmd) {
        if (cmd == "SEND" && (std::cin >> arg)) send_file(peer, arg);
        else if (cmd == "RECV" && (std::cin >> arg)) {
            while (recv_line(peer, msg)) {
                if (msg == "FILE") { recv_file(peer, arg); break; }
            }
        } else if (cmd == "QUIT") break;
    }

    closesocket(peer);
    WSACleanup();
    return 0;
}

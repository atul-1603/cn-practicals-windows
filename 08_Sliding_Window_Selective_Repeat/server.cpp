#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <map>
#include <string>

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9008);
    bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));

    std::cout << "Selective Repeat Receiver listening on UDP 9008...\n";
    int rcv_base = 0;
    std::map<int, std::string> buffer;
    bool drop_seq2_once = true;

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

        std::cout << "Received Frame seq=" << seq << " (" << data << ") -> Sending individual ACK " << seq << "\n";
        std::string ack = "ACK:" + std::to_string(seq);
        sendto(s, ack.data(), static_cast<int>(ack.size()), 0, reinterpret_cast<sockaddr*>(&cli), cli_len);

        if (seq >= rcv_base) {
            buffer[seq] = data;
            while (buffer.count(rcv_base)) {
                std::cout << "  -> Delivered in-order seq=" << rcv_base << " (" << buffer[rcv_base] << ")\n";
                buffer.erase(rcv_base);
                ++rcv_base;
            }
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}

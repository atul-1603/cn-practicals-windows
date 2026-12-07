#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

// Decode arbitrary length Hamming codeword (1-indexed bits)
char decode_hamming(std::vector<int>& code) {
    int n = static_cast<int>(code.size()) - 1; // 1-indexed
    int error_pos = 0;

    for (int p = 1; p <= n; p <<= 1) {
        int parity = 0;
        for (int i = 1; i <= n; ++i) {
            if (i & p) parity ^= code[i];
        }
        if (parity != 0) error_pos += p;
    }

    if (error_pos > 0 && error_pos <= n) {
        std::cout << "  [!] Single-bit error detected at position " << error_pos << " -> Correcting!\n";
        code[error_pos] ^= 1;
    } else {
        std::cout << "  [OK] No error detected.\n";
    }

    int val = 0, bit_idx = 0;
    for (int i = 1; i <= n; ++i) {
        if ((i & (i - 1)) != 0) { // Non-power-of-2 = data bit
            val |= (code[i] << bit_idx++);
        }
    }
    return static_cast<char>(val);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9004);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, 1);
    std::cout << "Hamming Receiver listening on port 9004...\n";

    SOCKET peer = accept(srv, nullptr, nullptr);
    closesocket(srv);

    char buf[1024]{};
    int len = recv(peer, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
        std::string frame(buf, len);
        std::cout << "Received Hamming frame: " << frame << "\n";
        std::vector<int> code(frame.size() + 1, 0);
        for (size_t i = 0; i < frame.size(); ++i) code[i + 1] = frame[i] - '0';
        char decoded = decode_hamming(code);
        std::cout << "Decoded ASCII Character: '" << decoded << "' (ASCII " << static_cast<int>(static_cast<unsigned char>(decoded)) << ")\n";
    }

    closesocket(peer);
    WSACleanup();
    return 0;
}

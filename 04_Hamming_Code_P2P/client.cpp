#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

std::string encode_hamming(unsigned char ch, int data_bits) {
    int r = 0;
    while ((1 << r) < (data_bits + r + 1)) ++r;
    int total = data_bits + r;

    std::vector<int> code(total + 1, 0);
    int bit_idx = 0;
    for (int i = 1; i <= total; ++i) {
        if ((i & (i - 1)) != 0) {
            code[i] = (ch >> bit_idx++) & 1;
        }
    }

    for (int p = 1; p <= total; p <<= 1) {
        int parity = 0;
        for (int i = 1; i <= total; ++i) {
            if (i & p) parity ^= code[i];
        }
        code[p] = parity;
    }

    std::string out;
    for (int i = 1; i <= total; ++i) out.push_back(static_cast<char>('0' + code[i]));
    return out;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9004);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed.\n";
        return 1;
    }

    char ch;
    int bits = 8, err_pos = 0;
    std::cout << "Enter ASCII character: ";
    std::cin >> ch;
    std::cout << "Bit width (7 or 8): ";
    std::cin >> bits;

    std::string frame = encode_hamming(static_cast<unsigned char>(ch), bits);
    std::cout << "Encoded Hamming frame (" << frame.size() << " bits): " << frame << "\n";

    std::cout << "Flip bit at 1-based position (0 for no error): ";
    std::cin >> err_pos;
    if (err_pos >= 1 && err_pos <= static_cast<int>(frame.size())) {
        frame[err_pos - 1] = (frame[err_pos - 1] == '0') ? '1' : '0';
        std::cout << "Transmitting corrupted frame: " << frame << "\n";
    }

    send(s, frame.data(), static_cast<int>(frame.size()), 0);
    closesocket(s);
    WSACleanup();
    return 0;
}

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

std::string mod2_div(std::string dividend, const std::string& divisor) {
    int pick = static_cast<int>(divisor.size());
    std::string tmp = dividend.substr(0, pick);
    int n = static_cast<int>(dividend.size());

    while (pick <= n) {
        if (tmp[0] == '1') {
            for (size_t i = 0; i < divisor.size(); ++i)
                tmp[i] = (tmp[i] == divisor[i]) ? '0' : '1';
        }
        tmp.erase(0, 1);
        if (pick < n) tmp.push_back(dividend[pick]);
        ++pick;
    }
    return tmp;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9005);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Connection failed.\n";
        return 1;
    }

    std::string data, poly;
    std::cout << "Enter binary data (e.g. 1101011011): ";
    std::cin >> data;
    std::cout << "Enter generator polynomial (e.g. 10011): ";
    std::cin >> poly;

    std::string padded = data + std::string(poly.size() - 1, '0');
    std::string crc = mod2_div(padded, poly);
    std::string frame = data + crc;
    std::cout << "CRC Remainder: " << crc << "\nTransmitted Frame: " << frame << "\n";

    int flip = 0;
    std::cout << "Flip bit at 1-based index to simulate error (0 = none): ";
    std::cin >> flip;
    if (flip >= 1 && flip <= static_cast<int>(frame.size())) {
        frame[flip - 1] = (frame[flip - 1] == '0') ? '1' : '0';
    }

    std::string payload = frame + "|" + poly;
    send(s, payload.data(), static_cast<int>(payload.size()), 0);

    closesocket(s);
    WSACleanup();
    return 0;
}

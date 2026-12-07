#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

constexpr double PI = 3.14159265358979323846;

std::string evaluate(const std::string& expr) {
    std::istringstream iss(expr);
    std::string op;
    iss >> op;

    // Trigonometry (input angle in degrees)
    if (op == "SIN" || op == "COS" || op == "TAN") {
        double deg = 0.0;
        if (!(iss >> deg)) return "Error: invalid angle";
        double rad = deg * PI / 180.0;
        if (op == "SIN") return std::to_string(std::sin(rad));
        if (op == "COS") return std::to_string(std::cos(rad));
        if (op == "TAN") return std::to_string(std::tan(rad));
    }

    // Arithmetic: <a> <+|-|*|/|^> <b>
    std::istringstream iss2(expr);
    double a = 0.0, b = 0.0;
    char sym = 0;
    if (iss2 >> a >> sym >> b) {
        switch (sym) {
            case '+': return std::to_string(a + b);
            case '-': return std::to_string(a - b);
            case '*': return std::to_string(a * b);
            case '/': return (b != 0.0) ? std::to_string(a / b) : "Error: division by zero";
            case '^': return std::to_string(std::pow(a, b));
            default:  return "Error: unknown operator";
        }
    }
    return "Error: unsupported format";
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9011);

    bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr));
    listen(srv, 1);
    std::cout << "Calculator Server listening on port 9011...\n";

    SOCKET peer = accept(srv, nullptr, nullptr);
    closesocket(srv);

    char buf[512]{};
    while (true) {
        int n = recv(peer, buf, sizeof(buf) - 1, 0);
        if (n <= 0) break;
        std::string req(buf, n);
        if (req == "QUIT") break;
        std::string res = evaluate(req);
        std::cout << "Request: " << req << " -> Result: " << res << "\n";
        send(peer, res.data(), static_cast<int>(res.size()), 0);
    }

    closesocket(peer);
    WSACleanup();
    return 0;
}

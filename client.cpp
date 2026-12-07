#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>

int main() {
    SetConsoleOutputCP(CP_UTF8);

    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &servAddr.sin_addr);

    if (connect(sock, (sockaddr*)&servAddr, sizeof(servAddr)) == SOCKET_ERROR) {
        std::cerr << "Connect failed. Is server.exe running?\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::string msg = "Hello from C++ client!";
    send(sock, msg.data(), (int)msg.size(), 0);

    char buf[1024]{};
    int bytes = recv(sock, buf, sizeof(buf) - 1, 0);
    if (bytes > 0) {
        std::cout << "Server replied: " << std::string(buf, bytes) << "\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
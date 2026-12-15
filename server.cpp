#define _WIN32_WINNT 0x0601
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>

#pragma comment(lib, "ws2_32.lib")

struct Clientinfo {
    std::string method;
    std::string path;
    std::map<std::string, std::string> queryParams;
};

std::map<std::string, std::string> parseQueryString(const std::string& query) {
    std::map<std::string, std::string> params;
    std::stringstream ss(query);
    std::string pair;

    while (std::getline(ss, pair, '&')) {
        size_t eqPos = pair.find('=');
        if (eqPos != std::string::npos) {
            std::string key = pair.substr(0, eqPos);
            std::string value = pair.substr(eqPos + 1);
            params[key] = value;
        } else if (!pair.empty()) {
            params[pair] = "";
        }
    }
    return params;
}

struct Message {
    int mess_id = 0;
    int sender_id = 0;
    int receiver_id = 0;
    std::string text = "";
    std::string timestamp = "";
};

std::vector<Message> messages;
int NextMessageId = 1;
std::mutex messagesMutex;

void addMessage(int sender_id, int receiver_id, const std::string& text, const std::string& timestamp) {
    Message msg;
    msg.mess_id = NextMessageId++;
    msg.sender_id = sender_id;
    msg.receiver_id = receiver_id;
    msg.text = text;
    msg.timestamp = timestamp;

    std::lock_guard<std::mutex> Lock(messagesMutex);
    messages.push_back(msg);
}

bool ParseHTTPS(const std::string& request, Clientinfo& clientinfo) {
    if (request.empty()) return false;
    else {
        std::istringstream stream(request);
        std::string firstLine;
        std::getline(stream, firstLine);
        size_t probel = firstLine.find(' ');
        if (probel == std::string::npos) return false;
        else {
            clientinfo.method = firstLine.substr(0, probel);
            if (firstLine.find(' ', probel + 1) == std::string::npos) return false;
            else {
                size_t probel_2 = firstLine.find(' ', probel + 1);
                std::string query_text = firstLine.substr(probel + 1, probel_2 - (probel + 1));
                if (query_text.find('?') != std::string::npos) {
                    size_t questPos = query_text.find('?');
                    clientinfo.path = query_text.substr(0, questPos);
                    std::string queryString = query_text.substr(questPos + 1);
                    clientinfo.queryParams = parseQueryString(queryString);
                }
                else {
                    clientinfo.path = query_text;
                }
            }
        }
    }

    return !clientinfo.path.empty();
}

int main() {
    WSADATA wsaData{};
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Помилка WSAStartup\n";
        return 1;
    }

    SOCKET listenSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSock == INVALID_SOCKET) {
        std::cerr << "Помилка створення сокета\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1
    addr.sin_port = htons(8080);

    if (bind(listenSock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Помилка bind\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    if (listen(listenSock, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Помилка listen\n";
        closesocket(listenSock);
        WSACleanup();
        return 1;
    }

    std::cout << "C++ TCP-сервер слухає 127.0.0.1:8080...\n";

    while (true) {
        SOCKET clientSock = accept(listenSock, nullptr, nullptr);
        if (clientSock == INVALID_SOCKET) continue;

        char buf[1024]{};
        int bytes = recv(clientSock, buf, sizeof(buf) - 1, 0);
        if (bytes > 0) {
            std::string msg(buf, bytes);
            std::cout << "Отримано (" << bytes << " байт): " << msg << "\n";

            std::string reply = "OK: " + msg;
            send(clientSock, reply.data(), (int)reply.size(), 0);
        }
        closesocket(clientSock);
    }

    closesocket(listenSock);
    WSACleanup();
    return 0;
}
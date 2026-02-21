// client.cpp
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

SOCKET clientSocket;
bool isConnected = false;

void receiveMessages() {
    char buffer[1024];
    while (isConnected) {
        memset(buffer, 0, sizeof(buffer));
        int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (bytesReceived > 0) {
            cout << "\n" << buffer << "> "; // \n чтобы вывести сообщение над строкой ввода
        } else {
            cout << "\nСервер разорвал соединение." << endl;
            isConnected = false;
            break;
        }
    }
}

int main() {
    SetConsoleOutputCP(65001); // Включаем UTF-8 в консоли
    SetConsoleCP(65001);       // Включаем UTF-8 для ввода
    
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Ошибка WSAStartup" << endl;
        return 1;
    }

    string ip = "127.0.0.1";
    int port = 8000;

    cout << "=== Консольный Чат ===" << endl;
    cout << "Введите IP сервера (Enter для 127.0.0.1): ";
    string inputIp;
    getline(cin, inputIp);
    if (!inputIp.empty()) ip = inputIp;

    cout << "Введите Порт (Enter для 8000): ";
    string inputPort;
    getline(cin, inputPort);
    if (!inputPort.empty()) {
        try { port = stoi(inputPort); } catch (...) { port = 8000; }
    }

    cout << "Введите ваше имя: ";
    string username;
    getline(cin, username);
    if (username.empty()) username = "Guest";

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cerr << "Ошибка сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);

    cout << "Подключение к " << ip << ":" << port << "..." << endl;

    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Не удалось подключиться. Проверьте, запущен ли сервер." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    isConnected = true;
    
    // Отправляем имя сразу после подключения
    send(clientSocket, username.c_str(), username.length(), 0);

    // Запускаем поток для приема сообщений
    thread recvThread(receiveMessages);

    cout << "Подключено! Введите сообщение. Для личного сообщения: /w <имя> <текст>" << endl;

    string message;
    while (isConnected) {
        cout << "> ";
        getline(cin, message);
        if (message == "/exit") break;
        
        if (!message.empty()) {
            send(clientSocket, message.c_str(), message.length(), 0);
        }
    }

    isConnected = false;
    closesocket(clientSocket);
    recvThread.join();
    WSACleanup();
    return 0;
}
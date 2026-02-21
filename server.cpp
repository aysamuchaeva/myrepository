// server.cpp
#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Структура для хранения информации о клиенте
struct Client {
    SOCKET sock;
    string name;
};

vector<Client> clients;
mutex clientsMutex; // Мьютекс для безопасной работы с вектором клиентов

void handleClient(SOCKET clientSocket) {
    char buffer[1024];
    string clientName = "Anonymous";
    bool loggedIn = false;

    // 1. Получение имени пользователя
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        clientName = string(buffer);
        // Убираем возможные символы перевода строки
        if (!clientName.empty() && clientName.back() == '\n') clientName.pop_back();
        if (!clientName.empty() && clientName.back() == '\r') clientName.pop_back();
        loggedIn = true;
        
        string welcomeMsg = "Сервер: Добро пожаловать, " + clientName + "!\n";
        send(clientSocket, welcomeMsg.c_str(), welcomeMsg.length(), 0);
        
        // Оповещение всех о новом пользователе
        string broadcastMsg = "Сервер: " + clientName + " присоединился к чату.\n";
        {
            lock_guard<mutex> lock(clientsMutex);
            for (auto& c : clients) {
                if (c.sock != clientSocket) {
                    send(c.sock, broadcastMsg.c_str(), broadcastMsg.length(), 0);
                }
            }
        }
    } else {
        closesocket(clientSocket);
        return;
    }

    // 2. Основной цикл приема сообщений
    while (true) {
        memset(buffer, 0, sizeof(buffer));
        bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0);

        if (bytesReceived <= 0) {
            break; // Клиент отключился
        }

        string message(buffer);
        // Убираем переносы строк для чистоты
        while (!message.empty() && (message.back() == '\n' || message.back() == '\r')) {
            message.pop_back();
        }

        if (message.empty()) continue;

        cout << "[" << clientName << "]: " << message << endl;

        // Проверка на приватное сообщение (формат: /w Имя Сообщение)
        bool isPrivate = false;
        string targetName;
        string actualMessage;

        if (message.substr(0, 3) == "/w ") {
            isPrivate = true;
            size_t spacePos = message.find(' ', 3);
            if (spacePos != string::npos) {
                targetName = message.substr(3, spacePos - 3);
                actualMessage = message.substr(spacePos + 1);
            }
        }

        lock_guard<mutex> lock(clientsMutex);
        for (auto& c : clients) {
            if (c.sock == clientSocket) continue; // Не отправлять самому себе

            string finalMsg;
            if (isPrivate) {
                if (c.name == targetName) {
                    finalMsg = "[Лично от " + clientName + "]: " + actualMessage + "\n";
                    send(c.sock, finalMsg.c_str(), finalMsg.length(), 0);
                    // Подтверждение отправителю
                    string confirm = "Сервер: Сообщение отправлено " + targetName + "\n";
                    send(clientSocket, confirm.c_str(), confirm.length(), 0);
                }
            } else {
                // Обычный чат
                finalMsg = "[" + clientName + "]: " + message + "\n";
                send(c.sock, finalMsg.c_str(), finalMsg.length(), 0);
            }
        }
    }

    // 3. Отключение клиента
    cout << clientName << " отключился." << endl;
    {
        lock_guard<mutex> lock(clientsMutex);
        for (auto it = clients.begin(); it != clients.end(); ++it) {
            if (it->sock == clientSocket) {
                clients.erase(it);
                break;
            }
        }
        
        // Оповещение об уходе
        string leaveMsg = "Сервер: " + clientName + " покинул чат.\n";
        for (auto& c : clients) {
            send(c.sock, leaveMsg.c_str(), leaveMsg.length(), 0);
        }
    }
    closesocket(clientSocket);
}

int main() {
    SetConsoleOutputCP(65001); // Включаем UTF-8 в консоли
    SetConsoleCP(65001);       // Включаем UTF-8 для ввода
    
    // Инициализация Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Ошибка WSAStartup" << endl;
        return 1;
    }

    // Настройка порта
    int port = 8000;
    cout << "Введите порт сервера (Enter для 8000): ";
    string input;
    getline(cin, input);
    if (!input.empty()) {
        try { port = stoi(input); } catch (...) { port = 8000; }
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "Ошибка создания сокета" << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY; // Слушать все интерфейсы
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cerr << "Ошибка bind. Возможно порт занят." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "Ошибка listen" << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Сервер запущен на порту " << port << "..." << endl;

    while (true) {
        sockaddr_in clientAddr;
        int clientAddrSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientAddrSize);

        if (clientSocket != INVALID_SOCKET) {
            cout << "Новое подключение!" << endl;
            {
                lock_guard<mutex> lock(clientsMutex);
                clients.push_back({clientSocket, ""});
            }
            thread(handleClient, clientSocket).detach();
        }
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}
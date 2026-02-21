# Компилятор
CXX = g++

# Флаги компилятора
CXXFLAGS = -std=c++11 -Wall -O2 #-g

# Библиотеки (Winsock для Windows)
LIBS = -lws2_32

# Имена исполняемых файлов
SERVER = server.exe
CLIENT = client.exe

# Исходные файлы
SERVER_SRC = server.cpp
CLIENT_SRC = client.cpp

# Цель по умолчанию
all: $(SERVER) $(CLIENT)

# Сборка сервера (напрямую из cpp в exe)
$(SERVER): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $@ server.cpp $(LIBS)

# Сборка клиента (напрямую из cpp в exe)
$(CLIENT): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o $@ client.cpp $(LIBS)

# Очистка проекта
clean:
	del /Q *.exe 2>nul || rm -f *.exe

# Запуск сервера
run-server: $(SERVER)
	./$(SERVER)

# Запуск клиента
run-client: $(CLIENT)
	./$(CLIENT)

# Пересборка (очистка + сборка)
rebuild: clean all

# Помощь
help:
	@echo "Доступные команды:"
	@echo "  make          - Скомпилировать сервер и клиент"
	@echo "  make clean    - Удалить exe файлы"
	@echo "  make rebuild  - Очистить и скомпилировать заново"
	@echo "  make run-server - Скомпилировать и запустить сервер"
	@echo "  make run-client - Скомпилировать и запустить клиент"
	@echo "  make help     - Показать эту справку"

.PHONY: all clean run-server run-client rebuild help
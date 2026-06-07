# Makefile for Collaborative Whiteboard

CXX = g++
CXXFLAGS = -std=c++14 -O2 -Wall

# 服务器
SERVER_SRC = net_server.cpp server_main.cpp
SERVER_LIBS = -lws2_32
SERVER_TARGET = server.exe

# 客户端
CLIENT_SRC = canvas.cpp toolbar.cpp chat_panel.cpp net_client.cpp app.cpp client_main.cpp
CLIENT_LIBS = -lws2_32 -lgdi32 -luser32
CLIENT_TARGET = client.exe

# 默认目标：编译所有
all: $(SERVER_TARGET) $(CLIENT_TARGET)

# 编译服务器
$(SERVER_TARGET): $(SERVER_SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(SERVER_LIBS)
	@echo "Server compiled: $(SERVER_TARGET)"

# 编译客户端
$(CLIENT_TARGET): $(CLIENT_SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(CLIENT_LIBS)
	@echo "Client compiled: $(CLIENT_TARGET)"

# 清理
clean:
	del /f $(SERVER_TARGET) $(CLIENT_TARGET) 2>nul
	@echo "Cleaned"

# 只编译服务器
server: $(SERVER_TARGET)

# 只编译客户端
client: $(CLIENT_TARGET)

# 运行服务器
run-server: $(SERVER_TARGET)
	./$(SERVER_TARGET)

# 运行客户端
run-client: $(CLIENT_TARGET)
	./$(CLIENT_TARGET)

.PHONY: all clean server client run-server run-client

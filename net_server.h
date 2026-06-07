#ifndef NET_SERVER_H
#define NET_SERVER_H

#include <winsock2.h>
#include <windows.h>
#include "protocol.h"
#include <vector>
#include <string>
#include <mutex>
#include <thread>

class WhiteboardServer
{
public:
  WhiteboardServer(int port = DEFAULT_PORT);
  ~WhiteboardServer();

  bool start();
  void stop();
  void run();

private:
  struct ClientInfo
  {
    SOCKET sock;
    std::string name;
  };

  void handleClient(SOCKET clientSock);
  void broadcast(const std::string &msg, SOCKET exclude = INVALID_SOCKET);
  void sendTo(SOCKET sock, const std::string &msg);
  void removeClient(SOCKET sock);
  void sendHistory(SOCKET sock);
  std::string buildUserList();

  int m_port;
  SOCKET m_serverSock;
  std::vector<ClientInfo> m_clients;
  std::vector<std::string> m_history;
  std::mutex m_mutex;
  bool m_running;
};

#endif

#ifndef NET_CLIENT_H
#define NET_CLIENT_H

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <functional>
#include <thread>

class NetworkClient
{
public:
  using MsgCallback = std::function<void(const std::string &)>;

  NetworkClient();
  ~NetworkClient();

  bool connect(const char *ip, int port);
  void disconnect();
  void sendMsg(const std::string &msg);
  void startReceiving(MsgCallback cb);
  bool isConnected() const { return m_sock != INVALID_SOCKET; }

private:
  void recvLoop();

  SOCKET m_sock;
  std::thread m_recvThread;
  MsgCallback m_onMsg;
  bool m_running;
};

#endif
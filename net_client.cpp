#include "protocol.h"
#include "net_client.h"

NetworkClient::NetworkClient() : m_sock(INVALID_SOCKET), m_running(false) {}

NetworkClient::~NetworkClient()
{
  disconnect();
}

bool NetworkClient::connect(const char *ip, int port)
{
  m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (m_sock == INVALID_SOCKET)
    return false;

  sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = inet_addr(ip);

  if (::connect(m_sock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
  {
    closesocket(m_sock);
    m_sock = INVALID_SOCKET;
    return false;
  }
  return true;
}

void NetworkClient::disconnect()
{
  m_running = false;
  if (m_sock != INVALID_SOCKET)
  {
    closesocket(m_sock);
    m_sock = INVALID_SOCKET;
  }
  if (m_recvThread.joinable())
    m_recvThread.join();
}

void NetworkClient::sendMsg(const std::string &msg)
{
  if (m_sock != INVALID_SOCKET)
  {
    ::send(m_sock, msg.c_str(), (int)msg.length(), 0);
  }
}

void NetworkClient::startReceiving(MsgCallback cb)
{
  m_onMsg = cb;
  m_running = true;
  m_recvThread = std::thread(&NetworkClient::recvLoop, this);
}

void NetworkClient::recvLoop()
{
  char buf[BUFFER_SIZE];
  std::string recvBuf;

  while (m_running)
  {
    int n = recv(m_sock, buf, BUFFER_SIZE - 1, 0);
    if (n <= 0)
      break;
    buf[n] = 0;
    recvBuf += buf;

    size_t pos;
    while ((pos = recvBuf.find(MSG_DELIM)) != std::string::npos)
    {
      std::string msg = recvBuf.substr(0, pos);
      recvBuf.erase(0, pos + 1);
      if (!msg.empty() && m_onMsg)
      {
        m_onMsg(msg);
      }
    }
  }

  m_sock = INVALID_SOCKET;
  m_running = false;
}
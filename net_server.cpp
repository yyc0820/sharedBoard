#include "net_server.h"
#include "protocol.h"
#include <stdio.h>

WhiteboardServer::WhiteboardServer(int port)
    : m_port(port), m_serverSock(INVALID_SOCKET), m_running(false) {}

WhiteboardServer::~WhiteboardServer()
{
  stop();
}

bool WhiteboardServer::start()
{
  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
  {
    printf("WSAStartup failed: %d\n", WSAGetLastError());
    return false;
  }

  m_serverSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (m_serverSock == INVALID_SOCKET)
  {
    printf("socket() failed: %d\n", WSAGetLastError());
    return false;
  }

  BOOL opt = TRUE;
  setsockopt(m_serverSock, SOL_SOCKET, SO_REUSEADDR,
             (const char *)&opt, sizeof(opt));

  sockaddr_in addr = {};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(m_port);

  if (bind(m_serverSock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
  {
    printf("bind() failed on port %d: %d\n", m_port, WSAGetLastError());
    closesocket(m_serverSock);
    return false;
  }

  if (listen(m_serverSock, MAX_CLIENTS) == SOCKET_ERROR)
  {
    printf("listen() failed: %d\n", WSAGetLastError());
    closesocket(m_serverSock);
    return false;
  }

  m_running = true;
  printf("============================================\n");
  printf("  Collaborative Whiteboard Server\n");
  printf("  Listening on port %d\n", m_port);
  printf("  Waiting for connections...\n");
  printf("============================================\n\n");
  return true;
}

void WhiteboardServer::stop()
{
  m_running = false;
  if (m_serverSock != INVALID_SOCKET)
  {
    closesocket(m_serverSock);
    m_serverSock = INVALID_SOCKET;
  }
  WSACleanup();
}

void WhiteboardServer::run()
{
  while (m_running)
  {
    sockaddr_in clientAddr = {};
    int len = sizeof(clientAddr);
    SOCKET clientSock = accept(m_serverSock, (sockaddr *)&clientAddr, &len);
    if (clientSock == INVALID_SOCKET)
      continue;

    printf("Connection from %s:%d\n",
           inet_ntoa(clientAddr.sin_addr), ntohs(clientAddr.sin_port));

    std::thread(&WhiteboardServer::handleClient, this, clientSock).detach();
  }
}

void WhiteboardServer::handleClient(SOCKET clientSock)
{
  char buf[BUFFER_SIZE];
  std::string name = "Unknown";
  std::string recvBuf;
  bool joined = false;

  while (m_running)
  {
    int n = recv(clientSock, buf, BUFFER_SIZE - 1, 0);
    if (n <= 0)
      break;
    buf[n] = 0;
    recvBuf += buf;

    size_t pos;
    while ((pos = recvBuf.find(MSG_DELIM)) != std::string::npos)
    {
      std::string msg = recvBuf.substr(0, pos);
      recvBuf.erase(0, pos + 1);
      if (msg.empty())
        continue;

      DrawOp op = Protocol::deserialize(msg);

      if (op.type() == MSG_JOIN && !joined)
      {
        name = op.text();
        joined = true;
        {
          std::lock_guard<std::mutex> lock(m_mutex);
          m_clients.push_back({clientSock, name});
        }
        printf("[%s] joined (total: %d online)\n",
               name.c_str(), (int)m_clients.size());

        sendHistory(clientSock);

        DrawOp usersOp;
        usersOp.setType(MSG_USERS);
        usersOp.setText(buildUserList());
        sendTo(clientSock, Protocol::serialize(usersOp));

        broadcast(Protocol::serialize(op), clientSock);
        continue;
      }

      if (op.isDrawOp())
      {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_history.push_back(Protocol::serialize(op));
      }

      if (op.type() == MSG_CLEAR)
      {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_history.clear();
      }

      broadcast(Protocol::serialize(op), clientSock);
    }
  }

  removeClient(clientSock);
  printf("[%s] left (total: %d online)\n",
         name.c_str(), (int)m_clients.size());

  DrawOp leaveOp;
  leaveOp.setType(MSG_LEAVE);
  leaveOp.setText(name);
  broadcast(Protocol::serialize(leaveOp));

  closesocket(clientSock);
}

void WhiteboardServer::broadcast(const std::string &msg, SOCKET exclude)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  for (auto &c : m_clients)
  {
    if (c.sock != exclude && c.sock != INVALID_SOCKET)
    {
      send(c.sock, msg.c_str(), (int)msg.length(), 0);
    }
  }
}

void WhiteboardServer::sendTo(SOCKET sock, const std::string &msg)
{
  if (sock != INVALID_SOCKET)
  {
    send(sock, msg.c_str(), (int)msg.length(), 0);
  }
}

void WhiteboardServer::removeClient(SOCKET sock)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  for (auto it = m_clients.begin(); it != m_clients.end(); ++it)
  {
    if (it->sock == sock)
    {
      m_clients.erase(it);
      return;
    }
  }
}

void WhiteboardServer::sendHistory(SOCKET sock)
{
  std::lock_guard<std::mutex> lock(m_mutex);
  for (auto &h : m_history)
  {
    sendTo(sock, h);
  }
}

std::string WhiteboardServer::buildUserList()
{
  std::string ul;
  for (size_t i = 0; i < m_clients.size(); i++)
  {
    if (i > 0)
      ul += ",";
    ul += m_clients[i].name;
  }
  return ul;
}

#ifndef APP_H
#define APP_H

#include <winsock2.h>
#include <windows.h>
#include <string>
#include <mutex>
#include "protocol.h"
#include "canvas.h"
#include "toolbar.h"
#include "chat_panel.h"
#include "net_client.h"

#define TOOLBAR_H 62
#define STATUS_H 24
#define WB_CANVAS_W 850
#define WB_CANVAS_H 600
#define WB_CHAT_W 310
#define WIN_W (WB_CANVAS_W + WB_CHAT_W)
#define WIN_H (TOOLBAR_H + WB_CANVAS_H + STATUS_H)

class WhiteboardApp
{
public:
  WhiteboardApp();
  ~WhiteboardApp();

  bool init(const char *serverIP, const char *username);
  int run();

  static WhiteboardApp *instance() { return s_instance; }
  LRESULT handleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

private:
  void onRecvMessage(const std::string &msg);
  void sendOp(const DrawOp &op);
  void sendChatMsg();
  DrawOp makeDrawOp(int x1, int y1, int x2, int y2);
  void updateTitle();
  void drawStatusBar(HDC hdc);
  void onPaint(HWND hwnd);
  void onMouseDown(int mx, int my);
  void onMouseMove(int mx, int my);
  void onMouseUp(int mx, int my);
  void onKeyDown(WPARAM key);
  void handleCommand(WPARAM wp);

  static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
  static WhiteboardApp *s_instance;

  Canvas m_canvas;
  Toolbar m_toolbar;
  ChatPanel m_chatPanel;
  NetworkClient m_client;

  HWND m_hwnd;
  std::string m_userName;
  int m_userCount;
  bool m_drawing;
  POINT m_startPt;
  POINT m_lastPt;
  std::mutex m_canvasMtx;
};

#endif

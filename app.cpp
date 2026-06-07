#include "app.h"
#include <stdio.h>
#include <winsock2.h>

WhiteboardApp *WhiteboardApp::s_instance = nullptr;

WhiteboardApp::WhiteboardApp()
    : m_canvas(WB_CANVAS_W, WB_CANVAS_H),
      m_toolbar(TOOLBAR_H, WB_CANVAS_W),
      m_chatPanel(WB_CANVAS_W, WB_CHAT_W, TOOLBAR_H, WB_CANVAS_H),
      m_hwnd(NULL), m_userCount(1), m_drawing(false)
{
  m_startPt = {0, 0};
  m_lastPt = {0, 0};
}

WhiteboardApp::~WhiteboardApp()
{
  s_instance = nullptr;
}

bool WhiteboardApp::init(const char *serverIP, const char *username)
{
  m_userName = username;

  WSADATA wsa;
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
  {
    printf("WSAStartup failed\n");
    return false;
  }

  printf("Connecting to %s:%d ...\n", serverIP, DEFAULT_PORT);
  if (!m_client.connect(serverIP, DEFAULT_PORT))
  {
    printf("Cannot connect to %s:%d (error: %d)\n",
           serverIP, DEFAULT_PORT, WSAGetLastError());
    return false;
  }
  printf("Connected!\n\n");

  DrawOp joinOp;
  joinOp.setType(MSG_JOIN);
  joinOp.setText(username);
  sendOp(joinOp);

  s_instance = this;

  HINSTANCE hInst = GetModuleHandle(NULL);
  WNDCLASSA wc = {};
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInst;
  wc.lpszClassName = "WhiteboardWnd";
  wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
  RegisterClassA(&wc);

  RECT winRect = {0, 0, WIN_W, WIN_H};
  AdjustWindowRect(&winRect, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);

  char title[256];
  sprintf(title, "Collaborative Whiteboard - %s", username);
  m_hwnd = CreateWindowA("WhiteboardWnd", title,
                         WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                         CW_USEDEFAULT, CW_USEDEFAULT,
                         winRect.right - winRect.left, winRect.bottom - winRect.top,
                         NULL, NULL, hInst, NULL);

  m_canvas.create(m_hwnd);
  m_chatPanel.create(m_hwnd);

  m_client.startReceiving([this](const std::string &msg)
                          { onRecvMessage(msg); });

  return true;
}

int WhiteboardApp::run()
{
  MSG m;
  while (GetMessage(&m, NULL, 0, 0))
  {
    if (m.message == WM_KEYDOWN && m.hwnd == m_chatPanel.getEditHandle())
    {
      if (m.wParam == VK_RETURN)
      {
        sendChatMsg();
        continue;
      }
    }
    TranslateMessage(&m);
    DispatchMessage(&m);
  }

  WSACleanup();
  return 0;
}

LRESULT CALLBACK WhiteboardApp::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
  if (s_instance)
  {
    return s_instance->handleMessage(hwnd, msg, wp, lp);
  }
  return DefWindowProc(hwnd, msg, wp, lp);
}

LRESULT WhiteboardApp::handleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
  switch (msg)
  {
  case WM_ERASEBKGND:
    return 1;

  case WM_PAINT:
    onPaint(hwnd);
    return 0;

  case WM_SETCURSOR:
  {
    if (LOWORD(lp) == HTCLIENT)
    {
      POINT pt;
      GetCursorPos(&pt);
      ScreenToClient(hwnd, &pt);
      if (pt.y >= TOOLBAR_H && pt.y < TOOLBAR_H + WB_CANVAS_H && pt.x < WB_CANVAS_W)
      {
        SetCursor(LoadCursor(NULL, IDC_CROSS));
      }
      else
      {
        SetCursor(LoadCursor(NULL, IDC_ARROW));
      }
      return TRUE;
    }
    break;
  }

  case WM_COMMAND:
    handleCommand(wp);
    return 0;

  case WM_LBUTTONDOWN:
    onMouseDown(LOWORD(lp), HIWORD(lp));
    return 0;

  case WM_MOUSEMOVE:
    onMouseMove(LOWORD(lp), HIWORD(lp));
    return 0;

  case WM_LBUTTONUP:
    onMouseUp(LOWORD(lp), HIWORD(lp));
    return 0;

  case WM_KEYDOWN:
    onKeyDown(wp);
    return 0;

  case WM_USER + 1:
    MessageBoxA(hwnd, "Disconnected from server", "Warning",
                MB_OK | MB_ICONWARNING);
    PostQuitMessage(0);
    return 0;

  case WM_DESTROY:
    m_client.disconnect();
    PostQuitMessage(0);
    return 0;
  }
  return DefWindowProc(hwnd, msg, wp, lp);
}

void WhiteboardApp::onRecvMessage(const std::string &msg)
{
  DrawOp op = Protocol::deserialize(msg);

  if (op.type() == MSG_USERS)
  {
    int cnt = 1;
    std::string txt = op.text();
    for (size_t i = 0; i < txt.size(); i++)
    {
      if (txt[i] == ',')
        cnt++;
    }
    m_userCount = cnt;
    updateTitle();
  }
  else if (op.type() == MSG_JOIN)
  {
    m_userCount++;
    updateTitle();
    char buf[256];
    sprintf(buf, "[+] %s joined", op.text().c_str());
    m_chatPanel.addMessage(buf);
  }
  else if (op.type() == MSG_LEAVE)
  {
    m_userCount--;
    if (m_userCount < 1)
      m_userCount = 1;
    updateTitle();
    char buf[256];
    sprintf(buf, "[-] %s left", op.text().c_str());
    m_chatPanel.addMessage(buf);
  }
  else if (op.type() == MSG_CHAT)
  {
    m_chatPanel.addMessage(op.text().c_str());
  }
  else
  {
    {
      std::lock_guard<std::mutex> lock(m_canvasMtx);
      m_canvas.executeOp(op);
    }
  }
  InvalidateRect(m_hwnd, NULL, FALSE);
}

void WhiteboardApp::sendOp(const DrawOp &op)
{
  m_client.sendMsg(Protocol::serialize(op));
}

void WhiteboardApp::sendChatMsg()
{
  std::string text = m_chatPanel.getAndClearInput();
  if (text.empty())
    return;

  char fullMsg[600];
  sprintf(fullMsg, "%s: %s", m_userName.c_str(), text.c_str());

  DrawOp op;
  op.setType(MSG_CHAT);
  op.setText(fullMsg);
  sendOp(op);
  m_chatPanel.addMessage(fullMsg);
}

DrawOp WhiteboardApp::makeDrawOp(int x1, int y1, int x2, int y2)
{
  DrawOp op;
  op.setType(m_toolbar.toolToMsgType());
  op.setX1(x1);
  op.setY1(y1);
  op.setX2(x2);
  op.setY2(y2);
  op.setR(GetRValue(m_toolbar.getColor()));
  op.setG(GetGValue(m_toolbar.getColor()));
  op.setB(GetBValue(m_toolbar.getColor()));
  op.setWidth(m_toolbar.getWidth());
  return op;
}

void WhiteboardApp::updateTitle()
{
  char title[256];
  sprintf(title, "Collaborative Whiteboard - %s [%d online]",
          m_userName.c_str(), m_userCount);
  SetWindowTextA(m_hwnd, title);
}

void WhiteboardApp::drawStatusBar(HDC hdc)
{
  RECT rc = {0, WIN_H - STATUS_H, WIN_W, WIN_H};
  FillRect(hdc, &rc, (HBRUSH)(COLOR_BTNFACE + 1));

  char buf[256];
  sprintf(buf, "  Connected | Users: %d | Tool: %s | Width: %dpx",
          m_userCount, m_toolbar.getToolName(), m_toolbar.getWidth());

  SetTextColor(hdc, RGB(0, 0, 0));
  SetBkMode(hdc, TRANSPARENT);
  DrawTextA(hdc, buf, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

  HPEN sepPen = CreatePen(PS_SOLID, 1, RGB(160, 160, 160));
  HPEN oldPen = (HPEN)SelectObject(hdc, sepPen);
  MoveToEx(hdc, 0, WIN_H - STATUS_H, NULL);
  LineTo(hdc, WIN_W, WIN_H - STATUS_H);
  SelectObject(hdc, oldPen);
  DeleteObject(sepPen);
}

void WhiteboardApp::onPaint(HWND hwnd)
{
  PAINTSTRUCT ps;
  HDC hdc = BeginPaint(hwnd, &ps);

  HDC memDC = CreateCompatibleDC(hdc);
  HBITMAP memBmp = CreateCompatibleBitmap(hdc, WIN_W, WIN_H);
  HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

  {
    std::lock_guard<std::mutex> lock(m_canvasMtx);
    m_canvas.blitTo(memDC, 0, TOOLBAR_H);
  }

  m_toolbar.draw(memDC, WIN_W);
  m_chatPanel.drawBackground(memDC);
  drawStatusBar(memDC);

  BitBlt(hdc, 0, 0, WIN_W, WIN_H, memDC, 0, 0, SRCCOPY);

  SelectObject(memDC, oldBmp);
  DeleteObject(memBmp);
  DeleteDC(memDC);
  EndPaint(hwnd, &ps);
}

void WhiteboardApp::onMouseDown(int mx, int my)
{
  if (my < TOOLBAR_H)
  {
    RECT clearBtn = {420, 4, 480, 28};
    if (m_toolbar.handleClick(mx, my))
    {
      if (PtInRect(&clearBtn, {mx, my}))
      {
        DrawOp op;
        op.setType(MSG_CLEAR);
        {
          std::lock_guard<std::mutex> lock(m_canvasMtx);
          m_canvas.executeOp(op);
        }
        sendOp(op);
      }
      InvalidateRect(m_hwnd, NULL, FALSE);
      return;
    }
    return;
  }

  int cx = mx;
  int cy = my - TOOLBAR_H;
  if (cx >= 0 && cx < WB_CANVAS_W && cy >= 0 && cy < WB_CANVAS_H)
  {
    m_drawing = true;
    m_startPt = {cx, cy};
    m_lastPt = {cx, cy};
    if (m_toolbar.isShapeTool())
    {
      std::lock_guard<std::mutex> lock(m_canvasMtx);
      m_canvas.save();
    }
  }
}

void WhiteboardApp::onMouseMove(int mx, int my)
{
  if (!m_drawing)
    return;
  int cx = mx;
  int cy = my - TOOLBAR_H;
  if (cx < 0)
    cx = 0;
  if (cy < 0)
    cy = 0;
  if (cx >= WB_CANVAS_W)
    cx = WB_CANVAS_W - 1;
  if (cy >= WB_CANVAS_H)
    cy = WB_CANVAS_H - 1;

  DrawOp op;

  if (m_toolbar.getTool() == TOOL_PEN)
  {
    op = makeDrawOp(m_lastPt.x, m_lastPt.y, cx, cy);
    {
      std::lock_guard<std::mutex> lock(m_canvasMtx);
      m_canvas.executeOp(op);
    }
    sendOp(op);
    m_lastPt = {cx, cy};
  }
  else if (m_toolbar.getTool() == TOOL_ERASER)
  {
    op = makeDrawOp(m_lastPt.x, m_lastPt.y, cx, cy);
    op.setType(MSG_ERASE);
    op.setWidth(m_toolbar.getWidth() * 6);
    op.setR(255);
    op.setG(255);
    op.setB(255);
    {
      std::lock_guard<std::mutex> lock(m_canvasMtx);
      m_canvas.executeOp(op);
    }
    sendOp(op);
    m_lastPt = {cx, cy};
  }
  else if (m_toolbar.isShapeTool())
  {
    std::lock_guard<std::mutex> lock(m_canvasMtx);
    m_canvas.restore();
    op = makeDrawOp(m_startPt.x, m_startPt.y, cx, cy);
    m_canvas.executeOp(op);
  }

  InvalidateRect(m_hwnd, NULL, FALSE);
}

void WhiteboardApp::onMouseUp(int mx, int my)
{
  if (!m_drawing)
    return;
  m_drawing = false;

  int cx = mx;
  int cy = my - TOOLBAR_H;
  if (cx < 0)
    cx = 0;
  if (cy < 0)
    cy = 0;
  if (cx >= WB_CANVAS_W)
    cx = WB_CANVAS_W - 1;
  if (cy >= WB_CANVAS_H)
    cy = WB_CANVAS_H - 1;

  if (m_toolbar.isShapeTool())
  {
    std::lock_guard<std::mutex> lock(m_canvasMtx);
    m_canvas.restore();
    DrawOp op = makeDrawOp(m_startPt.x, m_startPt.y, cx, cy);
    m_canvas.executeOp(op);
    sendOp(op);
  }

  InvalidateRect(m_hwnd, NULL, FALSE);
}

void WhiteboardApp::onKeyDown(WPARAM key)
{
  switch (key)
  {
  case 'P':
    m_toolbar.setTool(TOOL_PEN);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'L':
    m_toolbar.setTool(TOOL_LINE);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'R':
    m_toolbar.setTool(TOOL_RECT);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'O':
    m_toolbar.setTool(TOOL_CIRCLE);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'F':
    m_toolbar.setTool(TOOL_FILL_RECT);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'G':
    m_toolbar.setTool(TOOL_FILL_CIRCLE);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case 'E':
    m_toolbar.setTool(TOOL_ERASER);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  case VK_DELETE:
  {
    DrawOp op;
    op.setType(MSG_CLEAR);
    {
      std::lock_guard<std::mutex> lock(m_canvasMtx);
      m_canvas.executeOp(op);
    }
    sendOp(op);
    InvalidateRect(m_hwnd, NULL, FALSE);
    break;
  }
  }
}

void WhiteboardApp::handleCommand(WPARAM wp)
{
  if (LOWORD(wp) == ID_CHAT_SEND)
  {
    sendChatMsg();
  }
}
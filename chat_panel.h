#ifndef CHAT_PANEL_H
#define CHAT_PANEL_H

#include <windows.h>
#include <string>

#define ID_CHAT_SEND 1001
#define ID_CHAT_EDIT 1002
#define ID_CHAT_LIST 1003

class ChatPanel
{
public:
  ChatPanel(int canvasW, int panelW, int toolbarH, int canvasH);
  void create(HWND parent);
  void addMessage(const char *text);
  std::string getAndClearInput();
  void drawBackground(HDC hdc);
  HWND getEditHandle() const { return m_hEdit; }
  int panelWidth() const { return m_panelW; }

private:
  int m_canvasW;
  int m_panelW;
  int m_toolbarH;
  int m_canvasH;
  HWND m_hList;
  HWND m_hEdit;
  HWND m_hSendBtn;
};

#endif
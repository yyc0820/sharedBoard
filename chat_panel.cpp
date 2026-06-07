#include "chat_panel.h"

ChatPanel::ChatPanel(int canvasW, int panelW, int toolbarH, int canvasH)
    : m_canvasW(canvasW), m_panelW(panelW),
      m_toolbarH(toolbarH), m_canvasH(canvasH),
      m_hList(NULL), m_hEdit(NULL), m_hSendBtn(NULL) {}

void ChatPanel::create(HWND parent)
{
  HINSTANCE hInst = (HINSTANCE)GetWindowLongPtr(parent, GWLP_HINSTANCE);
  int px = m_canvasW;
  int cy = m_toolbarH;

  m_hList = CreateWindowA("LISTBOX", "",
                          WS_CHILD | WS_VISIBLE | WS_BORDER | LBS_NOINTEGRALHEIGHT |
                              WS_VSCROLL | LBS_NOTIFY,
                          px + 4, cy + 26, m_panelW - 8, m_canvasH - 66,
                          parent, (HMENU)ID_CHAT_LIST, hInst, NULL);

  m_hEdit = CreateWindowA("EDIT", "",
                          WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                          px + 4, cy + m_canvasH - 36, m_panelW - 72, 28,
                          parent, (HMENU)ID_CHAT_EDIT, hInst, NULL);

  m_hSendBtn = CreateWindowA("BUTTON", "Send",
                             WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             px + m_panelW - 64, cy + m_canvasH - 36, 58, 28,
                             parent, (HMENU)ID_CHAT_SEND, hInst, NULL);

  HFONT hFont = CreateFontA(16, 0, 0, 0, FW_NORMAL, 0, 0, 0,
                            DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, "Segoe UI");
  SendMessage(m_hList, WM_SETFONT, (WPARAM)hFont, TRUE);
  SendMessage(m_hEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
}

void ChatPanel::addMessage(const char *text)
{
  SendMessage(m_hList, LB_ADDSTRING, 0, (LPARAM)text);
  int count = (int)SendMessage(m_hList, LB_GETCOUNT, 0, 0);
  SendMessage(m_hList, LB_SETTOPINDEX, count - 1, 0);
}

std::string ChatPanel::getAndClearInput()
{
  char text[512] = {};
  GetWindowTextA(m_hEdit, text, sizeof(text) - 1);
  if (strlen(text) == 0)
    return "";
  SetWindowTextA(m_hEdit, "");
  return std::string(text);
}

void ChatPanel::drawBackground(HDC hdc)
{
  int px = m_canvasW;
  RECT bg = {px, m_toolbarH, px + m_panelW, m_toolbarH + m_canvasH};
  HBRUSH br = CreateSolidBrush(RGB(245, 245, 245));
  FillRect(hdc, &bg, br);
  DeleteObject(br);

  RECT header = {px, m_toolbarH, px + m_panelW, m_toolbarH + 24};
  FillRect(hdc, &header, (HBRUSH)(COLOR_BTNFACE + 1));
  SetTextColor(hdc, RGB(0, 0, 0));
  SetBkMode(hdc, TRANSPARENT);
  DrawTextA(hdc, "  Chat Room", -1, &header,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE);

  HPEN sepPen = CreatePen(PS_SOLID, 1, RGB(160, 160, 160));
  HPEN oldPen = (HPEN)SelectObject(hdc, sepPen);
  MoveToEx(hdc, px, m_toolbarH, NULL);
  LineTo(hdc, px, m_toolbarH + m_canvasH);
  SelectObject(hdc, oldPen);
  DeleteObject(sepPen);
}
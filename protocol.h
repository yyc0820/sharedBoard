#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <string>
#include "json.hpp"

using json = nlohmann::json;

#define DEFAULT_PORT 9000
#define BUFFER_SIZE 8192
#define MAX_CLIENTS 32
#define MSG_DELIM '\n' // 用于解决粘包的分隔符

enum MsgType
{
  MSG_PEN = 0,
  MSG_LINE,
  MSG_RECT,
  MSG_CIRCLE,
  MSG_ERASE,
  MSG_CLEAR,
  MSG_JOIN,
  MSG_LEAVE,
  MSG_USERS,
  MSG_CHAT,
  MSG_FILL_RECT,
  MSG_FILL_CIRCLE
};

class DrawOp
{
  friend void to_json(json &j, const DrawOp &op);
  friend void from_json(const json &j, DrawOp &op);

public:
  DrawOp()
      : m_type(MSG_PEN), m_x1(0), m_y1(0), m_x2(0), m_y2(0),
        m_r(0), m_g(0), m_b(0), m_width(1) {}

  bool isDrawOp() const
  {
    return m_type <= MSG_CLEAR;
  }

  MsgType type() const { return m_type; }
  int x1() const { return m_x1; }
  int y1() const { return m_y1; }
  int x2() const { return m_x2; }
  int y2() const { return m_y2; }
  int r() const { return m_r; }
  int g() const { return m_g; }
  int b() const { return m_b; }
  int width() const { return m_width; }
  const std::string &text() const { return m_text; }

  void setType(MsgType t) { m_type = t; }
  void setX1(int v) { m_x1 = v; }
  void setY1(int v) { m_y1 = v; }
  void setX2(int v) { m_x2 = v; }
  void setY2(int v) { m_y2 = v; }
  void setR(int v) { m_r = v; }
  void setG(int v) { m_g = v; }
  void setB(int v) { m_b = v; }
  void setWidth(int v) { m_width = v; }
  void setText(const std::string &v) { m_text = v; }

private:
  MsgType m_type;
  int m_x1, m_y1, m_x2, m_y2;
  int m_r, m_g, m_b;
  int m_width;
  std::string m_text;
};

inline void to_json(json &j, const DrawOp &op)
{
  j = json{
      {"t", op.m_type},
      {"x1", op.m_x1},
      {"y1", op.m_y1},
      {"x2", op.m_x2},
      {"y2", op.m_y2},
      {"r", op.m_r},
      {"g", op.m_g},
      {"b", op.m_b},
      {"w", op.m_width},
      {"s", op.m_text}};
}

inline void from_json(const json &j, DrawOp &op)
{
  j.at("t").get_to(op.m_type);
  j.at("x1").get_to(op.m_x1);
  j.at("y1").get_to(op.m_y1);
  j.at("x2").get_to(op.m_x2);
  j.at("y2").get_to(op.m_y2);
  j.at("r").get_to(op.m_r);
  j.at("g").get_to(op.m_g);
  j.at("b").get_to(op.m_b);
  j.at("w").get_to(op.m_width);
  j.at("s").get_to(op.m_text);
}

class Protocol
{
public:
  static std::string serialize(const DrawOp &op)
  {
    return json(op).dump() + MSG_DELIM;
  }

  static DrawOp deserialize(const std::string &msg)
  {
    try
    {
      return json::parse(msg).get<DrawOp>();
    }
    catch (...)
    {
      return DrawOp();
    }
  }
};

#endif
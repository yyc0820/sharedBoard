#include "net_server.h"

int main()
{
  WhiteboardServer server(DEFAULT_PORT);
  if (!server.start())
  {
    printf("Server startup failed.\n");
    return 1;
  }
  server.run();
  server.stop();
  return 0;
}

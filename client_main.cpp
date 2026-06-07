#include "app.h"
#include <winsock2.h>

int main()
{
  char serverIP[64] = "127.0.0.1";
  char username[32] = "";

  printf("=== Collaborative Whiteboard ===\n");
  printf("Server IP [127.0.0.1]: ");
  fgets(serverIP, sizeof(serverIP), stdin);
  serverIP[strcspn(serverIP, "\r\n")] = 0;
  if (strlen(serverIP) == 0)
    strcpy(serverIP, "127.0.0.1");

  printf("Your name: ");
  fgets(username, sizeof(username), stdin);
  username[strcspn(username, "\r\n")] = 0;
  if (strlen(username) == 0)
    strcpy(username, "User");

  WhiteboardApp app;
  if (!app.init(serverIP, username))
  {
    printf("Failed to connect.\n");
    return 1;
  }
  return app.run();
}

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <unistd.h>

#define BACKLOG 10

int main() {

  struct sockaddr_storage client_addr;
  struct addrinfo hints = {0};
  struct addrinfo *res;
  char recBuf[255];
  int getErr;

  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  if((getErr = (getaddrinfo("127.0.0.1", "3490", &hints, &res))) != 0) {
    exit(1);
  }

  int socketfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);

  if(socketfd == -1) {
    perror("socket");
    exit(1);
  }

  int yes = 1;
  if(setsockopt(socketfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) == -1) {
    perror("sockopt");
    exit(1);
  }

  if((bind(socketfd, res->ai_addr, res->ai_addrlen)) != 0) {
    perror("bind");
    exit(1);
  }
  freeaddrinfo(res);

  if((listen(socketfd, BACKLOG)) != 0) {
    perror("listen");
    exit(1);
  }

  while(1){
    socklen_t clientAddrSize = sizeof(client_addr);
    int new_fd = accept(socketfd, (struct sockaddr *) &client_addr, &clientAddrSize);

    if(new_fd == -1) {
      perror("accept");
    }
    while(1){
      ssize_t n = recv(new_fd, recBuf, sizeof(recBuf) - 1, 0);

      if(n == 0) {
        printf("Connection closed!\n");
        close(new_fd);
        break;
      } else if(n == -1) {
        perror("recieve");
        close(new_fd);
        break;
      } else {
        recBuf[n] = '\0';
        if(strncmp(recBuf, "close", 5) == 0){
          close(new_fd);
          printf("client close the connection\n");
          break;
        }
        printf("Bytes recieved: %zd\n", n);
        const char* sMsg = "Hi from server!\n";
        if(send(new_fd, sMsg, strlen(sMsg), 0) == -1) {
          perror("send");
          continue;
        } else if(send(new_fd, sMsg, strlen(sMsg), 0) < strlen(sMsg)) {
          printf("Partial send of the message!\n");
        } else {
          printf("Correctly sent the whole message\n");
        }
      }
    }
  }

  return 0;
}

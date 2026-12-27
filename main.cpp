#include <arpa/inet.h>
#include <cerrno>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <iterator>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/types.h>
#include <system_error>
#include <unistd.h>

class TcpConnection {
private:
  int client_fd;
  sockaddr_in client_address;

public:
  TcpConnection(int client_fd, sockaddr_in address)
      : client_fd(client_fd), client_address(address) {}
  uint16_t remotePort() const { return ntohs(client_address.sin_port); }

  std::string remoteIP() const {
    char ip[INET_ADDRSTRLEN];

    if (inet_ntop(AF_INET, &client_address.sin_addr, ip, sizeof(ip)) ==
        nullptr) {
      throw std::system_error(errno, std::generic_category(), "inet_ntop");
    }

    return std::string(ip);
  }
};

class TcpServer {
private:
  int server_fd{};
  sockaddr_in address{};

public:
  explicit TcpServer(uint16_t port, const std::string &ip = "127.0.0.1")
      : server_fd{::socket(AF_INET, SOCK_STREAM, 0)} {

    if (server_fd == -1) {
      throw std::system_error(errno, std::generic_category(), "socket");
    }
    address.sin_family = AF_INET;
    address.sin_port = port;
    if (inet_pton(AF_INET, ip.c_str(), &address.sin_addr) != 1) {
      close(server_fd);
      throw std::invalid_argument("invalid IPv4 address");
    }
  }
  void listen() {
    int result = ::bind(server_fd, reinterpret_cast<sockaddr *>(&address),
                        sizeof(address));
    if (result == -1) {
      throw std::system_error(errno, std::generic_category(), "bind");
    }

    int res = ::listen(server_fd, SOMAXCONN);
    if (res == -1) {
      throw std::system_error(errno, std::generic_category(), "bind");
    }
  }
  void run() {
    while (true) {
      sockaddr_in client_address{};
      socklen_t client_length = sizeof(client_address);

      int client_fd =
          ::accept(server_fd, reinterpret_cast<sockaddr *>(&client_address),
                   &client_length);
      TcpConnection connection{};
      connection.if (client_fd == -1) {
        perror("accept");
        close(server_fd);
        throw std::system_error(errno, std::generic_category(), "accept");
      }
      std::cout << "Client FD: " << client_fd << '\n';
    }
  }
  ~TcpServer() { ::close(server_fd); }
  TcpServer(const TcpServer &) = delete;
  TcpServer &operator=(const TcpServer &) = delete;
};

///////////////////////////////////////////////////
int main() {
  // create TCP socket

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd == -1) {
    perror("socket");
    return 1;
  }

  // bind to IP
  sockaddr_in address{};

  address.sin_family = AF_INET;
  address.sin_port = htons(8080);
  inet_pton(AF_INET, "127.0.0.1", &address.sin_addr);
  if (bind(server_fd, reinterpret_cast<sockaddr *>(&address),
           sizeof(address)) == -1) {
    perror("bind");
    close(server_fd);
    return 1;
  }
  // listen to port
  int result = listen(server_fd, SOMAXCONN);

  if (result == -1) {
    perror("listen");
    close(server_fd);
    return 1;
  }

  std::cout << "PID: " << getpid() << "\n";
  std::cout << "socket Id: " << server_fd << "\n";
  std::cout << "Waiting for client...\n";

  // accept
  int client_fd = accept(server_fd, nullptr, nullptr);

  if (client_fd == -1) {
    perror("accept");
    close(server_fd);
    return 1;
  }
  std::cout << "Client FD: " << client_fd << '\n';

  // recieve data
  char buffer[4096];
  std::string wow{};
  ssize_t bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);

  if (bytes_received == -1) {
    perror("recv");
  } else if (bytes_received == 0) {
    std::cout << "Client disconnected\n";
  } else {
    std::cout << "Received " << bytes_received << " bytes\n";
    std::cout.write(buffer, bytes_received);
    std::cout << '\n';
  }

  // send data
  std::string sendBuffer{"HTTP/1.1 200 OK\r\n"
                         "Content-Type: text/plain\r\n"
                         "Content-Length: 5\r\n"
                         "Connection: close\r\n"
                         "\r\n"
                         "Hello"};
  ssize_t bytes_sent =
      send(client_fd, sendBuffer.data(), sendBuffer.size(), MSG_NOSIGNAL);
  if (bytes_sent == -1) {
    perror("send");
  } else {
    std::cout << "Sent: " << bytes_sent << " bytes.";
  }
  close(client_fd);
  close(server_fd);
}

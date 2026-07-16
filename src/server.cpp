#include "server.hpp"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <stdexcept>

// Constructor
TCPServer::TCPServer(int port, size_t num_threads)
    : port_(port)
    , num_threads_(num_threads)
    , pool_(num_threads)
{
    std::cout << "[Server] Initialised\n"
              << "[Server] Port       : " << port_       << "\n"
              << "[Server] Threads    : " << num_threads_ << "\n";
}

// Destructor
TCPServer::~TCPServer() {
    stop();
}

// Create, Bind, Listen
int TCPServer::create_server_socket() {
    // Step 1 — Create socket
    int fd = socket(AF_INET,     // IPv4
                    SOCK_STREAM, // TCP
                    0);          // Auto protocol
    if (fd < 0)
        throw std::runtime_error(
            "socket() failed: " + 
            std::string(strerror(errno)));

    // Step 2 — Allow port reuse immediately after restart
    int opt = 1;
    if (setsockopt(fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &opt,
                   sizeof(opt)) < 0)
        throw std::runtime_error(
            "setsockopt() failed: " + 
            std::string(strerror(errno)));

    // Step 3 — Bind to port
    sockaddr_in addr{};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY; // Accept any interface
    addr.sin_port        = htons(port_); // Host to network byte order

    if (bind(fd,
             reinterpret_cast<sockaddr*>(&addr),
             sizeof(addr)) < 0)
        throw std::runtime_error(
            "bind() failed: " + 
            std::string(strerror(errno)));

    // Step 4 — Start listening
    // 128 = maximum pending connections queue
    if (listen(fd, 128) < 0)
        throw std::runtime_error(
            "listen() failed: " + 
            std::string(strerror(errno)));

    std::cout << "[Server] Socket ready on port " 
              << port_ << "\n";
    return fd;
}

// Main Accept Loop
void TCPServer::run() {
    // Create listening socket
    server_fd_ = create_server_socket();
    running_   = true;

    std::cout << "[Server] Listening for connections...\n"
              << "[Server] Press Ctrl+C to stop\n"
              << "---------------------------------------\n";

    while (running_) {
        sockaddr_in client_addr{};
        socklen_t   client_len = sizeof(client_addr);

        // Blocks here waiting for client
        int client_fd = accept(
            server_fd_,
            reinterpret_cast<sockaddr*>(&client_addr),
            &client_len);

        // Check if server was stopped
        if (client_fd < 0) {
            if (!running_) break;
            std::cerr << "[Server] accept() error: "
                      << strerror(errno) << "\n";
            continue;
        }

        // Get client IP address
        std::string client_ip = 
            inet_ntoa(client_addr.sin_addr);
        int client_port = 
            ntohs(client_addr.sin_port);

        ++connections_handled_;

        std::cout << "[Server] New connection #"
                  << connections_handled_
                  << " from " << client_ip
                  << ":" << client_port << "\n";

        // Submit to thread pool
        // NOT handling here — hand off immediately
        pool_.submit([this, client_fd, client_ip]() {
            handle_client(client_fd, client_ip);
        });
    }

    std::cout << "[Server] Accept loop ended\n";
}

// Handle One Client — Runs In Worker Thread
void TCPServer::handle_client(int         client_fd,
                               std::string client_ip) {
    char    buffer[1024];
    ssize_t bytes_received = 0;

    std::cout << "[Worker] Handling client: "
              << client_ip << "\n";

    while (true) {
        // Clear buffer every iteration
        std::memset(buffer, 0, sizeof(buffer));

        // Wait for data from client
        bytes_received = recv(client_fd,
                              buffer,
                              sizeof(buffer) - 1,
                              0);

        // Client disconnected
        if (bytes_received == 0) {
            std::cout << "[Worker] Client "
                      << client_ip
                      << " disconnected\n";
            break;
        }

        // recv error
        if (bytes_received < 0) {
            std::cerr << "[Worker] recv() error: "
                      << strerror(errno) << "\n";
            break;
        }

        // Build response
        std::string message(buffer, bytes_received);
        std::string response = 
            "[Echo] " + message;

        std::cout << "[Worker] Received from "
                  << client_ip << " : "
                  << message;

        // Send response back
        ssize_t bytes_sent = send(client_fd,
                                  response.c_str(),
                                  response.size(),
                                  0);
        if (bytes_sent < 0) {
            std::cerr << "[Worker] send() error: "
                      << strerror(errno) << "\n";
            break;
        }
    }

    // Always close client socket
    close(client_fd);
}

// Stop Server
void TCPServer::stop() {
    if (!running_) return;

    running_ = false;

    // Close server socket
    // This unblocks the accept() call
    if (server_fd_ >= 0) {
        close(server_fd_);
        server_fd_ = -1;
    }

    std::cout << "[Server] Stopped\n"
              << "[Server] Total connections: "
              << connections_handled_ << "\n";
}

// Diagnostics
size_t TCPServer::connections_handled() const {
    return connections_handled_.load();
}

bool TCPServer::is_running() const {
    return running_.load();
}
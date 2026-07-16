#pragma once
#include "thread_pool.hpp"
#include <string>
#include <atomic>

class TCPServer {
public:
    // Constructor — set port and thread count
    TCPServer(int port, size_t num_threads);

    // Destructor — clean shutdown
    ~TCPServer();

    // Prevent copying
    TCPServer(const TCPServer&)            = delete;
    TCPServer& operator=(const TCPServer&) = delete;

    // Start accepting connections
    // Blocks until stop() is called
    void run();

    // Stop the server cleanly
    void stop();

    // Diagnostics
    size_t connections_handled() const;
    bool   is_running()          const;

private:
    // Create, bind, listen on socket
    int create_server_socket();

    // Handle one client connection
    // Runs inside thread pool worker
    void handle_client(int         client_fd,
                       std::string client_ip);

    // Configuration
    int    port_;
    size_t num_threads_;

    // Runtime state
    int              server_fd_ = -1;
    ThreadPool       pool_;
    std::atomic<bool>   running_{false};
    std::atomic<size_t> connections_handled_{0};
};
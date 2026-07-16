#include "server.hpp"
#include <iostream>
#include <csignal>
#include <stdexcept>

// Global server pointer for signal handler
static TCPServer* g_server = nullptr;

// Signal Handler
// Ctrl+C sends SIGINT
// kill command sends SIGTERM
void signal_handler(int signal) {
    std::cout << "\n[Main] Signal " << signal
              << " received\n"
              << "[Main] Shutting down server...\n";

    if (g_server != nullptr) {
        g_server->stop();
    }
}

// Print Usage Instructions
void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name
              << " [port] [num_threads]\n"
              << "  port        : listening port"
                 " (default: 8080)\n"
              << "  num_threads : worker thread count"
                 " (default: 4)\n"
              << "Example:\n"
              << "  " << program_name << " 8080 4\n";
}

// Main Entry Point
int main(int argc, char* argv[]) {

    // ── Default configuration ──
    int    port        = 8080;
    size_t num_threads = 4;

    // ── Parse command line arguments ──
    if (argc >= 2) {
        // Check for help flag
        std::string arg = argv[1];
        if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        }
        port = std::stoi(argv[1]);
    }
    if (argc >= 3) {
        num_threads = std::stoul(argv[2]);
    }

    // ── Validate arguments ──
    if (port <= 0 || port > 65535) {
        std::cerr << "[Error] Invalid port: "
                  << port << "\n"
                  << "Port must be between"
                     " 1 and 65535\n";
        return 1;
    }

    if (num_threads == 0) {
        std::cerr << "[Error] Thread count"
                     " must be >= 1\n";
        return 1;
    }

    // ── Register signal handlers ──
    std::signal(SIGINT,  signal_handler); // Ctrl+C
    std::signal(SIGTERM, signal_handler); // kill

    // ── Print startup banner ──
    std::cout << "-------------------------------\n"
              << "   TCP ThreadPool Server\n"
              << "   C++17 | Linux Sockets\n"
              << "-------------------------------\n"
              << "[Main] Port    : " << port        << "\n"
              << "[Main] Threads : " << num_threads  << "\n"
              << "-------------------------------\n";

    // ── Create and run server ──
    try {
        TCPServer server(port, num_threads);
        g_server = &server;

        // Blocks here until stop() called
        server.run();

    } catch (const std::invalid_argument& e) {
        std::cerr << "[Error] Invalid argument: "
                  << e.what() << "\n";
        return 1;

    } catch (const std::runtime_error& e) {
        std::cerr << "[Error] Runtime error: "
                  << e.what() << "\n";
        return 1;

    } catch (const std::exception& e) {
        std::cerr << "[Error] Unexpected error: "
                  << e.what() << "\n";
        return 1;
    }

    // ── Clean exit ──
    g_server = nullptr;
    std::cout << "[Main] Server shut down cleanly\n"
              << "[Main] Goodbye\n";
    return 0;
}
# Multithreaded TCP Server with Thread Pool — C++17

A production-quality TCP server built from scratch in C++17 
using Linux socket API and a custom thread pool — handling 
multiple concurrent client connections efficiently without 
spawning a new thread per connection.

Built and tested on Ubuntu (WSL2).  
Zero external dependencies — pure C++17 standard library + POSIX.

## 📌 Project Context

This project was built as a **portfolio demonstration** 
of my C++ systems programming and Linux networking knowledge.

I designed and implemented the full codebase from scratch 
in 2 days — including the thread-safe task queue, thread 
pool, TCP server, and concurrent Python stress test client.

**Background:**  
My previous engineering experience covers bare-metal 
embedded firmware (STM32, ARM Cortex-M4), RTOS-based 
distributed systems (CAN bus, Body Control Module), 
and Linux systems programming (TCP/IP, socket programming, 
concurrency) — studied and applied during a 6-month 
professional programme at Vector India, Chennai (2024).

This project translates that systems knowledge into 
a pure Linux C++ software engineering context — 
demonstrating the same concurrency, memory management, 
and debugging skills in a server-side environment.


> Built: July 2025  
> Environment: WSL2 Ubuntu 22.04, g++ 11, C++17


## 🎯 Why This Project

Most beginner TCP servers spawn a **new thread per client**:

```cpp
// Naive approach — breaks under load
while(true) {
    int client = accept(...);
    std::thread(handle, client).detach(); // ❌ unlimited threads
}

Problem:

Each thread = ~8MB stack allocation
1000 clients = 8GB RAM just for stacks
OS context switching collapses under load
No control over resource usage
This project solves it with a Thread Pool:

Fixed N worker threads regardless of client count
Task queue decouples connection acceptance from processing
Bounded, predictable resource usage under any load


🏗️ Architecture

Clients                    Server                    Workers
────────                   ──────                    ───────
Client 1 ──┐
Client 2 ──┤──→ TCPServer ──→ TaskQueue ──→ Worker Thread 0
Client 3 ──┤    accept()      (mutex        Worker Thread 1
Client N ──┘    loop           protected)   Worker Thread 2
                 ↓                          Worker Thread 3
              submit(task)
              immediately
              back to accept()

Key insight:
accept() loop NEVER handles clients directly.
It only accepts and submits to the pool — always ready for next connection.

🧩 Components

1. TaskQueue (#include/task_queue.hpp)
Thread-safe FIFO queue that connects the server to worker threads.

   Feature	                    Implementation
Thread safety	         std::mutex on every access
Worker sleep/wake	     std::condition_variable
Zero busy-waiting	     Workers sleep until task arrives
Clean shutdown	         notify_all() wakes every worker
Shutdown signal	         std::optional returns nullopt on exit

2. ThreadPool (#include/thread_pool.hpp)
Manages a fixed pool of worker threads.

    Feature	                   Implementation
Fixed worker count	     Configurable at construction
RAII design	             Workers join() cleanly in destructor
Lock-free diagnostics	 std::atomic counters
Copy/move disabled	     Unique thread ownership enforced

3. TCPServer (include/server.hpp)
Accepts connections and hands them to the thread pool.

    Feature	                   Implementation
Socket creation	         socket() → bind() → listen()
Port reuse	             SO_REUSEADDR — no 60s wait on restart
Signal handling	         SIGINT / SIGTERM — clean shutdown
Client handling	         Submitted to thread pool immediately
Diagnostics	Connection   counter, running state

🔑 Key Engineering Decisions

    Decision	                      Why
std::condition_variable	    Zero CPU waste while workers idle — no spinning
std::optional from pop()	Clean shutdown signal without exceptions
std::atomic counters	    Lock-free reads — no mutex overhead for diagnostics
RAII throughout	            No resource leaks under any exit path
SO_REUSEADDR	            Restart server immediately after stop
notify_all() on shutdown	Every worker guaranteed to wake and exit
notify_one() on task push	Only one worker needed per task — no thundering herd
emplace_back for threads	std::thread is not copyable — direct construction needed

🐛 Concurrency Bugs This Design Prevents
      Bug Class	                    How Prevented
Race condition on queue	        std::mutex protects every queue access
Missed wake-up	                condition_variable uses predicate lambda
Worker starvation on shutdown	notify_all() guarantees all workers exit
File descriptor leak	        close(client_fd) always called in handle_client()
Double-free on copy	            Copy and move constructors explicitly deleted
Deadlock on shutdown	        shutdown_ flag checked inside lock before wait()


📁 Project Structure

tcp-threadpool-server/
│
├── include/
│   ├── task_queue.hpp      ← Thread-safe queue interface
│   ├── thread_pool.hpp     ← Thread pool interface  
│   └── server.hpp          ← TCP server interface
│
├── src/
│   ├── task_queue.cpp      ← Mutex + condition variable logic
│   ├── thread_pool.cpp     ← Worker thread lifecycle
│   ├── server.cpp          ← Linux socket API + client handling
│   └── main.cpp            ← Entry point + signal handling
│
├── client/
│   └── test_client.py      ← Multi-client concurrent stress test
│
├── Makefile
└── README.md


⚙️ Build & Run

Requirements
OS       : Linux or WSL2 (Ubuntu 20.04 / 22.04)
Compiler : g++ with C++17 support (g++ 9 or higher)
Tools    : make, python3

Check your compiler version
g++ --version

Build
make

Run server
./tcp_server [port] [num_threads]
# Example — port 8080, 4 worker threads:
./tcp_server 8080 4

Expected startup output
-------------------------------
   TCP ThreadPool Server
   C++17 | Linux Sockets
-------------------------------
[Main] Port    : 8080
[Main] Threads : 4
-------------------------------
[ThreadPool] Worker 0 started
[ThreadPool] Worker 1 started
[ThreadPool] Worker 2 started
[ThreadPool] Worker 3 started
[ThreadPool] Started 4 worker threads
[Server] Socket ready on port 8080
[Server] Listening for connections...
[Server] Press Ctrl+C to stop
------------------------------

Run stress test (open second terminal)
python3 client/test_client.py

Stop server
Ctrl + C #Kill Server

Other build targets
make clean      # Remove build artifacts
make rebuild    # Clean then rebuild
make run        # Build and run immediately
make sanitize   # Build with thread + address sanitizer

🧪 Test Results

-------------------------------
  TCP Server Stress Test
  Clients  : 10
  Messages : 5 per client
  Total    : 50
-------------------------------

[Client-00] Connected
[Client-01] Connected
[Client-02] Connected
... (all 10 connect simultaneously)

[Client-00] Recv: [Echo] Client-00 Message-1
[Client-01] Recv: [Echo] Client-01 Message-1
...

-------------------------------
  Test Complete
  Time     : 0.81s
  Success  : 50
  Failed   : 0
  Result   : ✅ PASSED
-------------------------------

10 simultaneous clients.
50 total messages.
Zero dropped. Zero race conditions detected.


🔄 Clean Shutdown Flow

Ctrl+C pressed
      ↓
SIGINT → signal_handler()
      ↓
server.stop()
      ↓
running_ = false
close(server_fd_)  ← unblocks accept()
      ↓
accept() returns error
run() loop exits
      ↓
TCPServer destructor
      ↓
ThreadPool destructor
queue_.shutdown()
notify_all() → all workers wake
      ↓
Each worker sees nullopt → exits
      ↓
join() waits for all threads
      ↓
Clean exit...
Zero leaks. Zero hanging threads.


💡 Concepts Demonstrated

C++ Engineering
├── C++17 features (std::optional, RAII, move semantics)
├── POSIX threads via std::thread
├── Mutex and condition variable design patterns
├── Atomic operations (lock-free counters)
├── Producer-consumer pattern
└── Resource management under concurrent load

Linux Systems Programming  
├── Socket API (socket, bind, listen, accept, recv, send)
├── Signal handling (SIGINT, SIGTERM)
├── File descriptor lifecycle management
├── Network byte order (htons, inet_ntoa)
└── SO_REUSEADDR socket option

Software Architecture
├── Layered design (Queue → Pool → Server → Main)
├── Interface/implementation separation (.hpp/.cpp)
├── RAII resource ownership
├── Clean shutdown sequencing
└── Separation of concerns


🚀 Possible Extensions

1.TLS/SSL encryption via OpenSSL
2.HTTP/1.1 request parser
3.Lock-free queue using std::atomic
4.Dynamic thread pool scaling
5.epoll() for event-driven I/O
6.Connection rate limiting
7.Persistent connection support (keep-alive)

👨‍💻 Author

Arun Kumar (aka ELARION)
Embedded Software & Systems Engineer
LinkedIn • https://www.linkedin.com/in/arun-kumar-619358210/
GitHub • https://github.com/arunanthony12
arunanthony47@gmail.com

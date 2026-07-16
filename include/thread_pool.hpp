#pragma once
#include "task_queue.hpp"
#include <vector>
#include <thread>
#include <atomic>

class ThreadPool {
public:
    // Create pool with fixed number of worker threads
    explicit ThreadPool(size_t num_threads);

    // Destructor — shuts down all workers cleanly
    ~ThreadPool();

    // Prevent copying — threads cannot be copied
    ThreadPool(const ThreadPool&)            = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    // Prevent moving
    ThreadPool(ThreadPool&&)                 = delete;
    ThreadPool& operator=(ThreadPool&&)      = delete;

    // Submit a task to the pool
    void submit(TaskQueue::Task task);

    // Getters for diagnostics
    size_t thread_count()     const;
    size_t tasks_completed()  const;
    size_t tasks_pending()    const;

private:
    // Each worker runs this loop forever
    // until shutdown is called
    void worker_loop();

    TaskQueue                queue_;
    std::vector<std::thread> workers_;
    std::atomic<size_t>      tasks_completed_{0};
    std::atomic<size_t>      tasks_pending_{0};
};
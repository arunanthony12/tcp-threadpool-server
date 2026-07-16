#include "thread_pool.hpp"
#include <iostream>

ThreadPool::ThreadPool(size_t num_threads) {
    // Reserve space to avoid reallocation
    workers_.reserve(num_threads);

    // Spawn exactly num_threads worker threads
    for (size_t i = 0; i < num_threads; ++i) {
        workers_.emplace_back([this, i]{
            std::cout << "[ThreadPool] Worker " 
                      << i << " started\n";
            worker_loop();
            std::cout << "[ThreadPool] Worker " 
                      << i << " exited\n";
        });
    }

    std::cout << "[ThreadPool] Started "
              << num_threads 
              << " worker threads\n";
}

ThreadPool::~ThreadPool() {
    // Signal all workers to stop
    queue_.shutdown();

    // Wait for every worker to finish
    for (auto& thread : workers_) {
        if (thread.joinable()) {
            thread.join();
        }
    }

    std::cout << "[ThreadPool] All workers exited\n"
              << "[ThreadPool] Tasks completed : "
              << tasks_completed_ << "\n";
}

void ThreadPool::submit(TaskQueue::Task task) {
    ++tasks_pending_;
    queue_.push(std::move(task));
}

void ThreadPool::worker_loop() {
    // Loop forever until shutdown
    while (true) {
        // Blocks here until task available
        // OR shutdown signal received
        auto task = queue_.pop();

        // nullopt means shutdown — exit loop
        if (!task) break;

        // Execute the task
        (*task)();

        // Update counters
        ++tasks_completed_;
        --tasks_pending_;
    }
}

size_t ThreadPool::thread_count() const {
    return workers_.size();
}

size_t ThreadPool::tasks_completed() const {
    return tasks_completed_.load();
}

size_t ThreadPool::tasks_pending() const {
    return tasks_pending_.load();
}
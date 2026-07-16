#pragma once
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <optional>

class TaskQueue {
public:
    using Task = std::function<void()>;

    // Add task to queue
    void push(Task task);

    // Get task from queue
    // Returns empty if shutdown
    std::optional<Task> pop();

    // Signal all workers to stop
    void shutdown();

    bool is_shutdown() const;
    bool is_empty() const;

private:
    std::queue<Task>         queue_;
    mutable std::mutex       mutex_;
    std::condition_variable  cv_;
    bool                     shutdown_ = false;
};
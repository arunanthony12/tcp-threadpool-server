#include "task_queue.hpp"

void TaskQueue::push(Task task) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(task));
    }
    // Wake ONE sleeping worker
    cv_.notify_one();
}

std::optional<TaskQueue::Task> TaskQueue::pop() {
    std::unique_lock<std::mutex> lock(mutex_);

    // Sleep until EITHER:
    // → New task arrives
    // → Shutdown is called
    cv_.wait(lock, [this]{
        return !queue_.empty() || shutdown_;
    });

    // Shutdown + empty = tell worker to exit
    if (shutdown_ && queue_.empty())
        return std::nullopt;

    // Take task from front
    Task task = std::move(queue_.front());
    queue_.pop();
    return task;
}

void TaskQueue::shutdown() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        shutdown_ = true;
    }
    // Wake ALL workers so they can exit
    cv_.notify_all();
}

bool TaskQueue::is_shutdown() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return shutdown_;
}

bool TaskQueue::is_empty() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return queue_.empty();
}
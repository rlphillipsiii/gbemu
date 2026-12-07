#pragma once

#include <chrono>
#include <functional>
#include <thread>

#include <filedescriptor.h>

class EventLooper {
public:
    using Callback = std::function<void()>;

    explicit EventLooper(Callback&& callback)
        : m_callback(std::move(callback)) {}
    ~EventLooper();

    bool start(const std::chrono::milliseconds& period);
    void stop();

private:
    FileDescriptor m_pipe;

    Callback m_callback;
    
    std::thread m_thread;
};

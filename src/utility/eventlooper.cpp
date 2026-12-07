#include "eventlooper.h"

#include <utility>

#include <fcntl.h>
#include <unistd.h>

#include <sys/timerfd.h>
#include <sys/epoll.h>

namespace {

std::pair<FileDescriptor, FileDescriptor> openPipes()
{
    int pipes[2];
    if (pipe2(pipes, O_NONBLOCK | O_CLOEXEC) == -1) {
        return std::make_pair(FileDescriptor(), FileDescriptor());
    }

    return std::make_pair(FileDescriptor(pipes[0]), FileDescriptor(pipes[1]));
}
    
} // namespace


EventLooper::~EventLooper()
{
    stop();
}

bool EventLooper::start(const std::chrono::milliseconds& period)
{
    FileDescriptor timer(timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK | TFD_CLOEXEC));
    if (timer.get() == -1) {
        return false;
    }

    auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(period);
    
    itimerspec spec{};
    spec.it_interval.tv_nsec = ns.count();

    if (timerfd_settime(timer.get(), 0, &spec, nullptr) == -1) {
        return false;
    }

    FileDescriptor epoll(epoll_create(1));
    if (epoll.get() == -1) {
        return false;
    }

    auto pipes = openPipes();
    
    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = timer.get();
    if (epoll_ctl(epoll.get(), EPOLL_CTL_ADD, timer.get(), &ev) == -1) {
        return false;
    }

    ev.data.fd = pipes.first.get();
    if (epoll_ctl(epoll.get(), EPOLL_CTL_ADD, pipes.first.get(), &ev) == -1) {
        return false;
    }
    
    m_thread = std::thread(
        [
            callback = &m_callback,
            timerFd  = std::move(timer),
            epollFd  = std::move(epoll),
            pipeFd   = std::move(pipes.first)
         ]()
        {
            epoll_event events[2];
            while (true) {
                int count = epoll_wait(epollFd.get(), events, sizeof(events) / sizeof(epoll_event), -1);
                for (int i = 0; i < count; i++) {
                    auto e = &events[i];
                    if (!(e->events & EPOLLIN)) {
                        continue;
                    }

                    if (timerFd == e->data.fd) {
                        (*callback)();
                    }

                    if (pipeFd == e->data.fd) {
                        break;
                    }
                }
            }
        }
    );

    m_pipe = std::move(pipes.second);
    return true;
}
    
void EventLooper::stop()
{
    if (m_pipe.valid()) {
        char exitMessage = 'e';

        auto count = ::write(m_pipe.get(), &exitMessage, sizeof(exitMessage));
        (void)count;
    }
    
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

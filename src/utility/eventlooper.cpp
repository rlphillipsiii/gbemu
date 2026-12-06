#include "eventlooper.h"

#include <sys/timerfd.h>
#include <sys/epoll.h>

namespace {

}

EventLooper::~EventLooper()
{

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

    epoll_event ev{};
    ev.events = EPOLLIN;
    ev.data.fd = timer.get();
    if (epoll_ctl(epoll.get(), EPOLL_CTL_ADD, timer.get(), &ev) == -1) {
        return false;
    }
        
    m_thread = std::thread(
        [callback = &m_callback, timerFd = std::move(timer), epollFd = std::move(epoll)]()
        {
            epoll_event events[1];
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
                }
            }
        }
    );

    return true;
}
    
void EventLooper::stop()
{
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

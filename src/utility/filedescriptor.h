#pragma once

#include <unistd.h>

#include <utility>

class FileDescriptor {
public:
    explicit FileDescriptor() : m_fd(-1) {}
    explicit FileDescriptor(int fd) : m_fd(fd) {}
    FileDescriptor(const FileDescriptor& other) : m_fd(dup(other.m_fd)) {}
    FileDescriptor(FileDescriptor&& other) : m_fd(other.release()) {}

    ~FileDescriptor() { ::close(m_fd); }

    inline int get() const { return m_fd; }
    inline int operator*() const { return m_fd; }
    inline int release() { return std::exchange(m_fd, -1); }

    inline void close() { ::close(m_fd); }

    bool operator==(int fd) const { return fd == m_fd; }

    bool valid() const { return m_fd > 0; }

    FileDescriptor& operator=(FileDescriptor&& other)
    {
        m_fd = other.release();
        return *this;
    }

private:
    int m_fd;
};

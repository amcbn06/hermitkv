#pragma once
#include <unistd.h>
#include <utility>

// RAII compliant file descriptor wrapper, inspired by unique_ptr<>
class Fd {
private:
    int fd_ = -1;
public:
    Fd() {

    }

    explicit Fd(int fd) : fd_(fd) {

    }

    ~Fd() {
        this->reset();
    }

    // Delete copy constructor and assignment to enforce the ownership
    // of the underlying fd
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;

    // Move constructor
    Fd(Fd&& other) : fd_(other.release()) {

    }

    // Move assignment
    Fd& operator=(Fd&& other) {
        if (this != &other) {
            this->reset(other.release());
        }
        return *this;
    }

    // Give up ownership of the fd without closing it
    int release() {
        return std::exchange(fd_, -1);
    }

    // Close the owned fd and adopt the provided one if specified
    void reset(int fd = -1) {
        // If we would reset with the same fd as the owned one,
        // we would close the owned fd and further store a closed fd
        if (fd_ == fd) {
            return;
        }
        // Close the owned fd if not already closed
        if (fd_ >= 0) {
            close(fd_);
        }
        // Adopt the new fd
        fd_ = fd;
    }

    // Return the raw fd without giving up ownership
    int get() const {
        return fd_;
    }

    // Check if the owned fd is valid
    bool valid() const {
        return fd_ >= 0;
    }

    explicit operator bool() const {
        return this->valid();
    }
};
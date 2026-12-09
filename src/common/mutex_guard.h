#pragma once
#include <pthread.h>

class MutexGuard {
public:
    // lock in the c'tor
    explicit MutexGuard(pthread_mutex_t& mutex) : mutex_(mutex) {
        pthread_mutex_lock(&mutex_);
    }
    // automatically unlock in the d'tor
    ~MutexGuard() {
        pthread_mutex_unlock(&mutex_);
    }

    MutexGuard(const MutexGuard&) = delete;
    MutexGuard& operator=(const MutexGuard&) = delete;

private:
    pthread_mutex_t& mutex_;    
};

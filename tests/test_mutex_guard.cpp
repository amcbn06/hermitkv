#include <pthread.h>
#include <cerrno>
#include <cstdio>
#include <stdexcept>

#include "common/mutex_guard.h"
#include "common/test.h"

// trylock fails with EBUSY while the mutex is held, and succeeds (so we release it again) when it is free
static bool is_locked(pthread_mutex_t& mutex) {
    if (pthread_mutex_trylock(&mutex) == EBUSY) {
        return true;
    }
    pthread_mutex_unlock(&mutex);
    return false;
}

int main() {
    pthread_mutex_t mutex;
    pthread_mutex_init(&mutex, nullptr);

    // 1. the mutex is held while the guard is alive and free once the scope ends
    {
        CHECK(!is_locked(mutex));
        {
            MutexGuard guard(mutex);
            CHECK(is_locked(mutex));
        }
        CHECK(!is_locked(mutex));
    }

    // 2. an exception thrown through the scope still releases the mutex
    {
        try {
            MutexGuard guard(mutex);
            CHECK(is_locked(mutex));
            throw std::runtime_error("cataclysmic error");
        }
        catch (const std::runtime_error&) {
            
        }
        CHECK(!is_locked(mutex));
    }

    // 3. an early return releases the mutex
    {
        auto early_return = [&mutex]() {
            MutexGuard guard(mutex);
            return 1;
        };
        CHECK(early_return() == 1);
        CHECK(!is_locked(mutex));
    }

    // 4. the same mutex can be locked by guard after guard
    {
        for (int i = 0; i < 3; ++i) {
            MutexGuard guard(mutex);
            CHECK(is_locked(mutex));
        }
        CHECK(!is_locked(mutex));
    }

    // 5. the guard locks the mutex it was given and not another one
    {
        pthread_mutex_t other;
        pthread_mutex_init(&other, nullptr);
        {
            MutexGuard guard(other);
            CHECK(is_locked(other));
            CHECK(!is_locked(mutex));
        }
        pthread_mutex_destroy(&other);
    }

    pthread_mutex_destroy(&mutex);

    if (exit_code_() == 0) {
        fprintf(stdout, "%s: all ok\n", __FILE__);
    }
    return exit_code_();
}

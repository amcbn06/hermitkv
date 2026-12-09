#pragma once
#include <pthread.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/mutex_guard.h"

class Store {
public:
    Store() {
        pthread_mutex_init(&mutex_, nullptr);
    }

    ~Store() {
        pthread_mutex_destroy(&mutex_);
    }

    // a store owns a mutex, so copying it would be wrong
    Store(const Store&) = delete;
    Store& operator=(const Store&) = delete;

    void set(const std::string& key, const std::string& value) {
        MutexGuard guard(mutex_);
        umap_[key] = value;
    }

    std::optional<std::string> get(const std::string& key) const {
        MutexGuard guard(mutex_);
        auto it = umap_.find(key);
        if (it == umap_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    bool del(const std::string& key) {
        MutexGuard guard(mutex_);
        auto it = umap_.find(key);
        if (it == umap_.end()) {
            return false;
        }
        umap_.erase(it);
        return true;
    }

    std::vector<std::string> keys() const {
        MutexGuard guard(mutex_);
        std::vector<std::string> result;
        for (const auto& [key, value] : umap_) {
            result.push_back(key);
        }
        return result;
    }

private:
    // mutable so const methods like get and keys can lock it
    // the const specifier guarantees that the logical state of
    // the class does not change (for example in get) and locking
    // or unlocking the mutex does not violate that
    mutable pthread_mutex_t mutex_;
    std::unordered_map<std::string, std::string> umap_;
};

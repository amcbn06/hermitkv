#pragma once
#include <pthread.h>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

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
        pthread_mutex_lock(&mutex_);
        umap_[key] = value;
        pthread_mutex_unlock(&mutex_);
    }

    std::optional<std::string> get(const std::string& key) const {
        pthread_mutex_lock(&mutex_);
        // we store the value in an temporary variable so that
        // we can unlock after we read from the umap
        std::optional<std::string> value = std::nullopt;
        auto it = umap_.find(key);
        if (it != umap_.end()) {
            value = it->second;
        }
        pthread_mutex_unlock(&mutex_);
        return value;
    }

    bool del(const std::string& key) {
        pthread_mutex_lock(&mutex_);
        bool success = false;
        auto it = umap_.find(key);
        if (it != umap_.end()) {
            umap_.erase(it);
            success = true;
        }
        pthread_mutex_unlock(&mutex_);
        return success;
    }

    std::vector<std::string> keys() const {
        pthread_mutex_lock(&mutex_);
        std::vector<std::string> result;
        for (const auto& [key, value] : umap_) {
            result.push_back(key);
        }
        pthread_mutex_unlock(&mutex_);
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

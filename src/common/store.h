#pragma once
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

class Store {
public:
    void set(const std::string& key, const std::string& value) {
        umap_[key] = value;
    }

    std::optional<std::string> get(const std::string& key) const {
        auto it = umap_.find(key);
        if (it == umap_.end()) {
            return std::nullopt;
        }
        return it->second;
    }

    bool del(const std::string& key) {
        auto it = umap_.find(key);
        if (it == umap_.end()) {
            return false;
        }
        umap_.erase(it);
        return true;
    }

    std::vector<std::string> keys() const {
        std::vector<std::string> result;
        for (const auto& [key, value] : umap_) {
            result.push_back(key);
        }
        return result;
    }

private:
    std::unordered_map<std::string, std::string> umap_;
};

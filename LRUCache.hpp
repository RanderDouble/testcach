#pragma once
#include <list>
#include <unordered_map>

template <typename Key, typename Value>
class LRUCache {
public:
    LRUCache(size_t capacity)
    : capacity_(capacity) { }

    Value* Get(const Key& key) {
        auto it = lru_cache_.find(key);
        if (it == lru_cache_.end())
            return nullptr;
        pagekeys_.splice(pagekeys_.begin(), pagekeys_, it->second);
        return &(it->second->second);
    }

    void Put(const Key& key, Value value) {
        auto it = lru_cache_.find(key);
        if (it != lru_cache_.end()) {
            pagekeys_.splice(pagekeys_.begin(), pagekeys_, it->second);
            it->second->second = value;
            return;
        }
        if (lru_cache_.size() >= capacity_) {
            lru_cache_.erase(pagekeys_.back().first);
            pagekeys_.pop_back();
        }
        pagekeys_.push_front({key, value});
        lru_cache_[key] = pagekeys_.begin();
    }

private:
    size_t capacity_;
    std::list<std::pair<Key, Value>> pagekeys_;
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> lru_cache_;
};

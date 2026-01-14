#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include <unordered_map>
#include <list>
#include <mutex>
#include <chrono>
#include <optional>

template<typename Key, typename Value>
class LRUCache {
public:
    using TimePoint = std::chrono::steady_clock::time_point;
    
    struct CacheEntry {
        Value value;
        TimePoint expiry;
        
        CacheEntry(Value&& v, TimePoint exp) 
            : value(std::move(v)), expiry(exp) {}
    };

    explicit LRUCache(size_t capacity, std::chrono::seconds ttl = std::chrono::seconds(300))
        : capacity_(capacity), ttl_(ttl) {}

    void put(const Key& key, Value value) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto now = std::chrono::steady_clock::now();
        auto expiry = now + ttl_;
        
        auto it = cacheMap_.find(key);
        if (it != cacheMap_.end()) {
            cacheList_.erase(it->second);
            cacheMap_.erase(it);
        }
        
        if (cacheList_.size() >= capacity_) {
            auto last = cacheList_.back();
            cacheMap_.erase(last.first);
            cacheList_.pop_back();
        }
        
        cacheList_.emplace_front(key, CacheEntry(std::move(value), expiry));
        cacheMap_[key] = cacheList_.begin();
    }

    std::optional<Value> get(const Key& key) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = cacheMap_.find(key);
        if (it == cacheMap_.end()) {
            return std::nullopt;
        }
        
        auto now = std::chrono::steady_clock::now();
        if (now > it->second->second.expiry) {
            cacheList_.erase(it->second);
            cacheMap_.erase(it);
            return std::nullopt;
        }
        
        cacheList_.splice(cacheList_.begin(), cacheList_, it->second);
        return it->second->second.value;
    }

    bool contains(const Key& key) const {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = cacheMap_.find(key);
        if (it == cacheMap_.end()) {
            return false;
        }
        
        auto now = std::chrono::steady_clock::now();
        return now <= it->second->second.expiry;
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        cacheList_.clear();
        cacheMap_.clear();
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return cacheList_.size();
    }

    void setCapacity(size_t capacity) {
        std::lock_guard<std::mutex> lock(mutex_);
        capacity_ = capacity;
        while (cacheList_.size() > capacity_) {
            auto last = cacheList_.back();
            cacheMap_.erase(last.first);
            cacheList_.pop_back();
        }
    }

    void setTTL(std::chrono::seconds ttl) {
        ttl_ = ttl;
    }

private:
    using ListIterator = typename std::list<std::pair<Key, CacheEntry>>::iterator;
    
    size_t capacity_;
    std::chrono::seconds ttl_;
    std::list<std::pair<Key, CacheEntry>> cacheList_;
    std::unordered_map<Key, ListIterator> cacheMap_;
    mutable std::mutex mutex_;
};

#endif

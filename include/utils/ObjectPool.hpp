#ifndef OBJECT_POOL_HPP
#define OBJECT_POOL_HPP

#include <vector>
#include <memory>
#include <mutex>
#include <functional>

template<typename T>
class ObjectPool {
public:
    using ResetFunc = std::function<void(T&)>;
    
    explicit ObjectPool(size_t initialSize = 64, ResetFunc resetFunc = nullptr) 
        : resetFunc_(resetFunc) {
        pool_.reserve(initialSize);
        for (size_t i = 0; i < initialSize; ++i) {
            pool_.push_back(std::make_unique<T>());
        }
    }

    template<typename... Args>
    std::unique_ptr<T, std::function<void(T*)>> acquire(Args&&... args) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::unique_ptr<T> obj;
        if (!pool_.empty()) {
            obj = std::move(pool_.back());
            pool_.pop_back();
            if (resetFunc_) {
                resetFunc_(*obj);
            }
        } else {
            obj = std::make_unique<T>(std::forward<Args>(args)...);
        }
        
        auto deleter = [this](T* ptr) {
            this->release(std::unique_ptr<T>(ptr));
        };
        
        return std::unique_ptr<T, std::function<void(T*)>>(obj.release(), deleter);
    }

    void release(std::unique_ptr<T> obj) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pool_.size() < maxSize_) {
            pool_.push_back(std::move(obj));
        }
    }

    void setMaxSize(size_t maxSize) {
        maxSize_ = maxSize;
    }

    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return pool_.size();
    }

private:
    std::vector<std::unique_ptr<T>> pool_;
    mutable std::mutex mutex_;
    ResetFunc resetFunc_;
    size_t maxSize_ = 1024;
};

#endif

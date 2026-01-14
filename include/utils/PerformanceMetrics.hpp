#ifndef PERFORMANCE_METRICS_HPP
#define PERFORMANCE_METRICS_HPP

#include <chrono>
#include <atomic>
#include <string>
#include <unordered_map>
#include <mutex>

class PerformanceMetrics {
public:
    struct Metrics {
        std::atomic<uint64_t> totalRequests{0};
        std::atomic<uint64_t> successfulRequests{0};
        std::atomic<uint64_t> failedRequests{0};
        std::atomic<uint64_t> cacheHits{0};
        std::atomic<uint64_t> cacheMisses{0};
        std::atomic<uint64_t> totalBytesReceived{0};
        std::atomic<uint64_t> totalBytesSent{0};
        std::atomic<uint64_t> dnsLookups{0};
        std::atomic<uint64_t> connectionReuses{0};
        std::atomic<uint64_t> newConnections{0};
        std::atomic<double> totalResponseTime{0.0};
        std::chrono::steady_clock::time_point startTime;
        
        Metrics() : startTime(std::chrono::steady_clock::now()) {}
        
        // Delete copy and move operations since atomics can't be copied
        Metrics(const Metrics&) = delete;
        Metrics& operator=(const Metrics&) = delete;
        Metrics(Metrics&&) = delete;
        Metrics& operator=(Metrics&&) = delete;
        
        double getAverageResponseTime() const {
            uint64_t total = successfulRequests.load();
            if (total == 0) return 0.0;
            return totalResponseTime.load() / total;
        }
        
        double getRequestsPerSecond() const {
            auto now = std::chrono::steady_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - startTime).count();
            if (duration == 0) return 0.0;
            return static_cast<double>(totalRequests.load()) / duration;
        }
        
        double getCacheHitRatio() const {
            uint64_t total = cacheHits.load() + cacheMisses.load();
            if (total == 0) return 0.0;
            return static_cast<double>(cacheHits.load()) / total;
        }
        
        double getConnectionReuseRatio() const {
            uint64_t total = connectionReuses.load() + newConnections.load();
            if (total == 0) return 0.0;
            return static_cast<double>(connectionReuses.load()) / total;
        }
    };

    static PerformanceMetrics& getInstance() {
        static PerformanceMetrics instance;
        return instance;
    }

    inline void recordRequest() { metrics_.totalRequests++; }
    inline void recordSuccess(double responseTime) { 
        metrics_.successfulRequests++; 
        double current = metrics_.totalResponseTime.load();
        while (!metrics_.totalResponseTime.compare_exchange_weak(current, current + responseTime));
    }
    inline void recordFailure() { metrics_.failedRequests++; }
    inline void recordCacheHit() { metrics_.cacheHits++; }
    inline void recordCacheMiss() { metrics_.cacheMisses++; }
    inline void recordBytesReceived(uint64_t bytes) { metrics_.totalBytesReceived.fetch_add(bytes); }
    inline void recordBytesSent(uint64_t bytes) { metrics_.totalBytesSent.fetch_add(bytes); }
    inline void recordDNSLookup() { metrics_.dnsLookups++; }
    inline void recordConnectionReuse() { metrics_.connectionReuses++; }
    inline void recordNewConnection() { metrics_.newConnections++; }

    const Metrics& getMetrics() const { return metrics_; }
    
    void reset() {
        metrics_.totalRequests.store(0);
        metrics_.successfulRequests.store(0);
        metrics_.failedRequests.store(0);
        metrics_.cacheHits.store(0);
        metrics_.cacheMisses.store(0);
        metrics_.totalBytesReceived.store(0);
        metrics_.totalBytesSent.store(0);
        metrics_.dnsLookups.store(0);
        metrics_.connectionReuses.store(0);
        metrics_.newConnections.store(0);
        metrics_.totalResponseTime.store(0.0);
        metrics_.startTime = std::chrono::steady_clock::now();
    }

    std::string getSummary() const {
        std::string summary;
        summary += "=== Performance Metrics ===\n";
        summary += "Total Requests: " + std::to_string(metrics_.totalRequests.load()) + "\n";
        summary += "Successful: " + std::to_string(metrics_.successfulRequests.load()) + "\n";
        summary += "Failed: " + std::to_string(metrics_.failedRequests.load()) + "\n";
        summary += "Avg Response Time: " + std::to_string(metrics_.getAverageResponseTime()) + " ms\n";
        summary += "Requests/sec: " + std::to_string(metrics_.getRequestsPerSecond()) + "\n";
        summary += "Cache Hit Ratio: " + std::to_string(metrics_.getCacheHitRatio() * 100) + "%\n";
        summary += "Connection Reuse Ratio: " + std::to_string(metrics_.getConnectionReuseRatio() * 100) + "%\n";
        summary += "Total Bytes Received: " + std::to_string(metrics_.totalBytesReceived.load()) + "\n";
        summary += "Total Bytes Sent: " + std::to_string(metrics_.totalBytesSent.load()) + "\n";
        summary += "DNS Lookups: " + std::to_string(metrics_.dnsLookups.load()) + "\n";
        return summary;
    }

private:
    PerformanceMetrics() = default;
    Metrics metrics_;
};

#endif

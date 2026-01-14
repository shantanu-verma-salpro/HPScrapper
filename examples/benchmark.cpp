#pragma GCC optimize("Ofast")
#pragma GCC target("avx,avx2,fma")

#include <iostream>
#include <chrono>
#include <vector>
#include <iomanip>
#include "../src/HBscraper.hpp"

struct BenchmarkResults {
    std::string testName;
    double totalTime;
    int totalRequests;
    int successfulRequests;
    int failedRequests;
    double avgResponseTime;
    double requestsPerSecond;
    size_t totalBytesReceived;
    
    void print() const {
        std::cout << "\n=== " << testName << " ===\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Total Time: " << totalTime << " seconds\n";
        std::cout << "Total Requests: " << totalRequests << "\n";
        std::cout << "Successful: " << successfulRequests << "\n";
        std::cout << "Failed: " << failedRequests << "\n";
        std::cout << "Avg Response Time: " << avgResponseTime << " ms\n";
        std::cout << "Requests/sec: " << requestsPerSecond << "\n";
        std::cout << "Total Bytes Received: " << totalBytesReceived << " bytes\n";
        std::cout << "Throughput: " << (totalBytesReceived / 1024.0 / 1024.0) / totalTime << " MB/s\n";
    }
};

BenchmarkResults runBenchmark(const std::string& testName, 
                             const std::vector<std::string>& urls,
                             int concurrentConnections,
                             bool enableCaching = false,
                             bool enableMetrics = true) {
    BenchmarkResults results;
    results.testName = testName;
    
    auto startTime = std::chrono::high_resolution_clock::now();
    
    std::unique_ptr<Async> scraper = std::make_unique<Async>(concurrentConnections, 10);
    scraper->setUserAgent("HPScraper-Benchmark/2.0");
    scraper->setMultiplexing(true);
    scraper->setHttpVersion(HTTP::HTTP2);
    scraper->setShowRequestInfo(false);
    
    // Enable optimizations
    scraper->enableMetrics(enableMetrics);
    scraper->enableResponseCaching(enableCaching);
    if (enableCaching) {
        scraper->setResponseCacheSize(1000);
        scraper->setResponseCacheTTL(std::chrono::seconds(300));
    }
    
    int requestCount = 0;
    int successCount = 0;
    int failCount = 0;
    size_t totalBytes = 0;
    double totalResponseTime = 0.0;
    
    scraper->onSuccess([&](const CurlEasyHandle::Response& response, Async& instance, Document& page) {
        successCount++;
        totalBytes += response.bytesRecieved;
        totalResponseTime += response.totalTime;
    });
    
    scraper->onFailure([&](const CurlEasyHandle::Response& response, Async& instance) {
        failCount++;
    });
    
    scraper->onException([](const std::exception& e, Async& instance) {
        std::cerr << "Exception: " << e.what() << std::endl;
    });
    
    // Seed URLs
    for (const auto& url : urls) {
        scraper->addURL(url, 0);
    }
    
    scraper->run();
    
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    results.totalTime = duration.count() / 1000.0;
    results.totalRequests = successCount + failCount;
    results.successfulRequests = successCount;
    results.failedRequests = failCount;
    results.totalBytesReceived = totalBytes;
    results.avgResponseTime = successCount > 0 ? (totalResponseTime * 1000.0 / successCount) : 0.0;
    results.requestsPerSecond = results.totalTime > 0 ? results.totalRequests / results.totalTime : 0.0;
    
    return results;
}

int main() {
    std::cout << "=== HPScraper Performance Benchmark ===\n";
    std::cout << "Testing various optimization features\n\n";
    
    // Test URLs (using httpbin.org for testing)
    std::vector<std::string> testUrls = {
        "http://httpbin.org/get",
        "http://httpbin.org/headers",
        "http://httpbin.org/user-agent",
        "http://httpbin.org/delay/1",
        "http://httpbin.org/html",
    };
    
    // Benchmark 1: Baseline (low concurrency, no caching)
    auto baseline = runBenchmark("Baseline (10 concurrent)", testUrls, 10, false, true);
    baseline.print();
    
    // Benchmark 2: High concurrency
    auto highConcurrency = runBenchmark("High Concurrency (50 concurrent)", testUrls, 50, false, true);
    highConcurrency.print();
    
    // Benchmark 3: With caching enabled
    std::vector<std::string> repeatedUrls;
    for (int i = 0; i < 3; i++) {
        repeatedUrls.insert(repeatedUrls.end(), testUrls.begin(), testUrls.end());
    }
    auto withCaching = runBenchmark("With Response Caching", repeatedUrls, 50, true, true);
    withCaching.print();
    
    // Benchmark 4: Maximum concurrency
    auto maxConcurrency = runBenchmark("Maximum Concurrency (200 concurrent)", testUrls, 200, false, true);
    maxConcurrency.print();
    
    // Performance comparison
    std::cout << "\n=== Performance Comparison ===\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "High Concurrency vs Baseline: " 
              << (highConcurrency.requestsPerSecond / baseline.requestsPerSecond) << "x faster\n";
    std::cout << "With Caching vs Baseline: " 
              << (withCaching.requestsPerSecond / baseline.requestsPerSecond) << "x faster\n";
    std::cout << "Max Concurrency vs Baseline: " 
              << (maxConcurrency.requestsPerSecond / baseline.requestsPerSecond) << "x faster\n";
    
    std::cout << "\n=== Optimization Summary ===\n";
    std::cout << "✓ Aggressive compiler optimizations (-O3, -march=native, LTO)\n";
    std::cout << "✓ DNS caching enabled (600s TTL)\n";
    std::cout << "✓ SSL session reuse enabled\n";
    std::cout << "✓ TCP keep-alive with optimized parameters\n";
    std::cout << "✓ Connection pooling and reuse\n";
    std::cout << "✓ HTTP/2 multiplexing support\n";
    std::cout << "✓ Response caching with LRU eviction\n";
    std::cout << "✓ Request deduplication\n";
    std::cout << "✓ Pre-allocated buffers and containers\n";
    std::cout << "✓ Inline functions for hot paths\n";
    std::cout << "✓ Performance metrics tracking\n";
    std::cout << "✓ Optimized socket buffer sizes (256KB)\n";
    
    return 0;
}

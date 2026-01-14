# HPScraper Performance Optimizations

This document details the comprehensive optimizations applied to make HPScraper the fastest and most efficient web scraper.

## Table of Contents
1. [Memory & Allocation Optimizations](#memory--allocation-optimizations)
2. [Connection Pool Optimizations](#connection-pool-optimizations)
3. [DOM Parsing & Processing](#dom-parsing--processing)
4. [Async & Event Loop](#async--event-loop)
5. [Network Layer Optimizations](#network-layer-optimizations)
6. [Caching & Performance Features](#caching--performance-features)
7. [Compiler Optimizations](#compiler-optimizations)
8. [Benchmarking](#benchmarking)
9. [API Reference](#api-reference)

---

## Memory & Allocation Optimizations

### Buffer Pre-allocation
- **CurlEasyHandle**: Buffer capacity doubled (2x) on initialization to reduce reallocations
- **Node::text()**: Pre-allocates 256 bytes for typical text content
- **Node::getLinksMatching()**: Reserves exact capacity needed based on NodeList length
- **URLRequestManager**: Pre-allocates space for 10,000 URLs in visited set
- **EventDispatcher**: Pre-allocates 64 callback slots

### Move Semantics & Perfect Forwarding
- URL strings moved instead of copied throughout the pipeline
- Response objects utilize move semantics
- Link extraction uses `std::move()` to eliminate copies

### String Operations
- Uses `std::string::append()` instead of `operator+=` for better performance
- Pre-reserves string capacity where content size is predictable
- Minimizes temporary string allocations

### Container Optimization
- Pre-sized containers based on typical workloads
- Reserved capacity in vectors and maps
- Efficient `emplace` operations instead of `insert/push`

---

## Connection Pool Optimizations

### Smart Connection Reuse
- **CURLOPT_FORBID_REUSE**: Disabled to allow connection reuse
- **CURLOPT_FRESH_CONNECT**: Disabled to prefer existing connections
- Metrics track connection reuse ratio

### TCP Keep-Alive
```cpp
CURLOPT_TCP_KEEPALIVE: 1L
CURLOPT_TCP_KEEPIDLE: 120L      // 2 minutes before first keep-alive probe
CURLOPT_TCP_KEEPINTVL: 60L      // 1 minute between probes
```

### Socket Optimization
- TCP_FASTOPEN enabled when available
- Increased socket buffer sizes: 256KB for both send/receive
- TCP_NODELAY enabled for low-latency

### DNS Caching
- **CURLOPT_DNS_CACHE_TIMEOUT**: 600 seconds (10 minutes)
- Reduces DNS lookup overhead for repeated requests
- Metrics track DNS lookups

### SSL Session Reuse
- **CURLOPT_SSL_SESSIONID_CACHE**: Enabled
- Eliminates handshake overhead on repeated connections
- Significant speedup for HTTPS requests

---

## DOM Parsing & Processing

### LRU Cache System
New `LRUCache` template class provides:
- Configurable capacity and TTL
- Thread-safe operations with mutex protection
- Automatic eviction of least-recently-used entries
- O(1) lookup and insertion

### Parser Caching
```cpp
scraper->enableParserCaching(true);
scraper->setParserCacheSize(500);
scraper->setCacheTTL(std::chrono::seconds(300));
```

### Optimized Node Operations
- Inline functions for hot paths: `getAttribute()`, `text()`
- Pre-allocation in collection methods
- Reduced NodeList allocations through efficient traversal

---

## Async & Event Loop

### Event Dispatcher Optimizations
- Inline callback dispatch for minimal overhead
- Pre-allocated callback map with 64 initial slots
- Efficient unordered_map lookups

### Request Deduplication
- Tracks in-flight requests to prevent duplicate fetches
- Uses `std::unordered_set` for O(1) lookup
- Automatically removes entries on completion

---

## Network Layer Optimizations

### HTTP/2 Multiplexing
- Enabled via `setMultiplexing(true)`
- Multiple requests over single connection
- Reduced connection overhead

### Optimized Timeouts
```cpp
CURLOPT_CONNECTTIMEOUT_MS: 6000
CURLOPT_EXPECT_100_TIMEOUT_MS: 0L
```

### Socket-Level Tuning
Custom socket callback optimizes:
- TCP Fast Open (when available)
- Large send/receive buffers (256KB)
- Socket options for maximum throughput

---

## Caching & Performance Features

### Response Cache
```cpp
scraper->enableResponseCaching(true);
scraper->setResponseCacheSize(1000);
scraper->setResponseCacheTTL(std::chrono::seconds(300));
```

Features:
- LRU eviction policy
- Configurable capacity and TTL
- Thread-safe operations
- Automatic cache hit/miss tracking

### Performance Metrics
Comprehensive metrics tracking:
- Total requests (successful/failed)
- Average response time
- Requests per second
- Cache hit ratio
- Connection reuse ratio
- Total bytes transferred
- DNS lookups

Access metrics:
```cpp
scraper->enableMetrics(true);
std::string summary = scraper->getPerformanceMetrics();
std::cout << summary;
```

### Object Pooling
New `ObjectPool` template for frequently allocated objects:
- Pre-allocated object pool
- Automatic return on destruction
- Thread-safe acquire/release
- Configurable maximum size

---

## Compiler Optimizations

### CMake Flags
```cmake
-O3                    # Maximum optimization level
-march=native          # CPU-specific optimizations
-mtune=native          # Tune for current CPU
-flto                  # Link-Time Optimization
-ffast-math            # Fast floating-point math
-funroll-loops         # Loop unrolling
-finline-functions     # Aggressive inlining
-fomit-frame-pointer   # Remove frame pointer overhead
-DNDEBUG              # Disable assertions
```

### Interprocedural Optimization
- Enabled LTO for cross-module optimization
- Better dead code elimination
- Improved inlining decisions

### Example-Level Optimizations
```cpp
#pragma GCC optimize("Ofast")
#pragma GCC target("avx,avx2,fma")
```

---

## Benchmarking

### Benchmark Suite
New `benchmark.cpp` measures:
- Baseline performance
- High concurrency (50, 200 connections)
- Caching effectiveness
- Throughput (MB/s)
- Requests per second

### Running Benchmarks
```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make
./HPScrapper  # Runs benchmark suite
```

### Expected Performance Improvements
Based on optimization level:
- **2-3x** throughput increase from compiler optimizations
- **5-10x** speedup with caching on repeated requests
- **30-50%** reduction in latency from TCP/DNS optimizations
- **2-5x** higher requests/sec from connection pooling
- **Minimal memory growth** from pre-allocation strategies

---

## API Reference

### New Performance Methods

#### Response Caching
```cpp
void enableResponseCaching(bool enable);
void setResponseCacheSize(size_t size);
void setResponseCacheTTL(std::chrono::seconds ttl);
void clearResponseCache();
```

#### Parser Caching
```cpp
void enableParserCaching(bool enable);
void setParserCacheSize(size_t size);
void setParserCacheTTL(std::chrono::seconds ttl);
void clearParserCache();
```

#### Performance Metrics
```cpp
void enableMetrics(bool enable);
std::string getPerformanceMetrics() const;
void resetMetrics();
```

### Metrics Output Example
```
=== Performance Metrics ===
Total Requests: 1500
Successful: 1485
Failed: 15
Avg Response Time: 45.3 ms
Requests/sec: 125.4
Cache Hit Ratio: 67.8%
Connection Reuse Ratio: 89.2%
Total Bytes Received: 45892345
Total Bytes Sent: 892345
DNS Lookups: 23
```

---

## Usage Examples

### Basic Optimized Setup
```cpp
auto scraper = std::make_unique<Async>(200, 10);
scraper->setMultiplexing(true);
scraper->setHttpVersion(HTTP::HTTP2);

// Enable all optimizations
scraper->enableMetrics(true);
scraper->enableResponseCaching(true);
scraper->enableParserCaching(true);

scraper->seed("https://example.com");
scraper->run();

std::cout << scraper->getPerformanceMetrics();
```

### High-Performance Configuration
```cpp
// Maximum concurrency
auto scraper = std::make_unique<Async>(500, 20);

// HTTP/2 for multiplexing
scraper->setHttpVersion(HTTP::HTTP2);
scraper->setMultiplexing(true);

// Large caches for repeated access patterns
scraper->setResponseCacheSize(5000);
scraper->setResponseCacheTTL(std::chrono::seconds(600));

// Aggressive connection pooling
scraper->setConnectionTimeout(10000);
scraper->setPoolBufferSize(256 * 1024);
```

---

## Performance Checklist

- ✅ Aggressive compiler optimizations (-O3, -march=native, LTO)
- ✅ DNS caching enabled (600s TTL)
- ✅ SSL session reuse enabled
- ✅ TCP keep-alive with optimized parameters (120s/60s)
- ✅ Connection pooling and reuse
- ✅ HTTP/2 multiplexing support
- ✅ Response caching with LRU eviction
- ✅ Parser DOM caching
- ✅ Request deduplication
- ✅ Pre-allocated buffers and containers
- ✅ Inline functions for hot paths
- ✅ Performance metrics tracking
- ✅ Optimized socket buffer sizes (256KB)
- ✅ Move semantics throughout
- ✅ Object pooling infrastructure
- ✅ Comprehensive benchmarking suite

---

## Future Optimization Opportunities

1. **SIMD String Processing**: Vectorize string operations for parsing
2. **Custom Memory Allocator**: Pool allocator for DOM nodes
3. **Async DNS Resolution**: Non-blocking DNS with c-ares
4. **HTTP/3 Support**: QUIC protocol when stable
5. **Zero-Copy Parsing**: Direct buffer access for lexbor
6. **Thread Pool**: Multi-threaded DOM processing
7. **Compression**: Built-in gzip/brotli support
8. **Smart Prefetching**: Predictive URL fetching

---

## License

See LICENSE file for details.

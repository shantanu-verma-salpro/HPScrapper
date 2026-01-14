# HPScraper Performance Guide

## Quick Performance Wins

### 1. Enable All Optimizations
```cpp
auto scraper = std::make_unique<Async>(200, 10);

// HTTP/2 for multiplexing
scraper->setMultiplexing(true);
scraper->setHttpVersion(HTTP::HTTP2);

// Enable caching
scraper->enableResponseCaching(true);
scraper->setResponseCacheSize(5000);
scraper->setResponseCacheTTL(std::chrono::seconds(600));

// Enable parser caching
scraper->enableParserCaching(true);
scraper->setParserCacheSize(1000);

// Enable metrics
scraper->enableMetrics(true);
```

### 2. Optimal Concurrency Settings
```cpp
// For high-throughput scraping
constexpr int concurrent_connections = 200;  // Adjust based on target server
constexpr int max_host_connections = 10;     // HTTP/2 can multiplex on fewer connections

// For memory-constrained environments
constexpr int concurrent_connections = 50;
constexpr int max_host_connections = 5;
```

### 3. Compiler Flags
Build with Release mode for maximum performance:
```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

## Performance Metrics

### Understanding Metrics Output
```
=== Performance Metrics ===
Total Requests: 1500              # All attempted requests
Successful: 1485                  # HTTP 200 responses
Failed: 15                        # Connection failures
Avg Response Time: 45.3 ms       # Mean response time
Requests/sec: 125.4              # Throughput
Cache Hit Ratio: 67.8%           # % of requests served from cache
Connection Reuse Ratio: 89.2%    # % of requests using existing connections
Total Bytes Received: 45892345   # Downloaded data
Total Bytes Sent: 892345         # Uploaded data
DNS Lookups: 23                  # Number of DNS resolutions
```

### Key Performance Indicators

#### Cache Hit Ratio
- **< 20%**: Cache not effective for your workload
- **20-50%**: Moderate cache effectiveness
- **50-80%**: Good cache utilization
- **> 80%**: Excellent cache performance

#### Connection Reuse Ratio
- **< 50%**: Poor connection pooling, increase pool size
- **50-80%**: Good connection reuse
- **> 80%**: Excellent connection management

#### Requests/Second
Typical performance ranges:
- **Local testing**: 500-2000 req/s
- **Internet scraping**: 50-200 req/s
- **Rate-limited sites**: 1-10 req/s

## Optimization Strategies

### For Repeated URL Patterns
If scraping the same URLs multiple times:
```cpp
scraper->enableResponseCaching(true);
scraper->setResponseCacheSize(10000);  // Large cache
scraper->setResponseCacheTTL(std::chrono::seconds(3600));  // 1 hour
```

Expected improvement: **5-10x faster** for cached requests

### For Large-Scale Crawling
High concurrency with minimal caching:
```cpp
auto scraper = std::make_unique<Async>(500, 20);
scraper->setResponseCacheSize(1000);  // Small cache for recent duplicates
scraper->setConnectionTimeout(5000);  // Shorter timeout
```

### For Bandwidth-Limited Environments
Optimize for low memory usage:
```cpp
auto scraper = std::make_unique<Async>(20, 5);
scraper->setResponseCacheSize(100);
scraper->setPoolBufferSize(16 * 1024);  // 16KB buffers
```

### For Parser-Heavy Workloads
When doing extensive DOM manipulation:
```cpp
scraper->enableParserCaching(true);
scraper->setParserCacheSize(1000);
```

## Benchmarking Your Setup

### Run the Benchmark Suite
```bash
cd build
./HPScrapper  # Runs benchmark.cpp
```

### Custom Benchmark
```cpp
auto startTime = std::chrono::high_resolution_clock::now();

scraper->enableMetrics(true);
scraper->seed("https://example.com");
scraper->run();

auto endTime = std::chrono::high_resolution_clock::now();
auto duration = std::chrono::duration_cast<std::chrono::seconds>(endTime - startTime);

std::cout << "Time: " << duration.count() << "s\n";
std::cout << scraper->getPerformanceMetrics();
```

## Memory Usage Optimization

### Pre-allocation Benefits
The library pre-allocates:
- Connection pool (sized to `concurrent_connections`)
- Response buffers (2x specified buffer size)
- URL visited set (10,000 entries)
- Event dispatcher callbacks (64 slots)

### Memory Footprint Estimation
```
Base memory per connection: ~50KB
- CURL handle: ~30KB
- Buffer (2x 1024): ~2KB
- Internal structures: ~18KB

For 200 connections: ~10MB
Cache (1000 entries, avg 50KB each): ~50MB
Total estimated: ~60MB
```

## Network Optimization Tips

### DNS Caching
Automatically enabled with 10-minute TTL. For longer sessions:
```cpp
// DNS cache is global per CURL instance
// Already optimized in CurlEasyHandle
```

### SSL Session Reuse
Enabled by default. Provides:
- **30-50%** faster HTTPS connections
- Reduced CPU usage
- Lower latency

### TCP Keep-Alive
Configured for optimal performance:
- Initial delay: 120 seconds
- Probe interval: 60 seconds
- Prevents connection drops on idle

## Troubleshooting Performance Issues

### Low Throughput
**Symptoms**: < 10 req/s on fast network
**Solutions**:
1. Increase concurrent connections
2. Check target server rate limits
3. Enable HTTP/2 multiplexing
4. Verify network latency (`ping`)

### High Memory Usage
**Symptoms**: > 500MB RAM
**Solutions**:
1. Reduce cache sizes
2. Lower concurrent connections
3. Decrease buffer sizes
4. Clear caches periodically

### Cache Misses
**Symptoms**: Cache hit ratio < 10%
**Solutions**:
1. Increase cache size
2. Increase TTL
3. Verify URL patterns (are they actually repeating?)
4. Check URL normalization

### Connection Failures
**Symptoms**: High failure rate
**Solutions**:
1. Increase timeout values
2. Add retry logic in onFailure
3. Check proxy settings
4. Verify network connectivity

## Advanced Tuning

### Custom Buffer Sizes
```cpp
// For small responses (< 10KB)
scraper->setPoolBufferSize(16 * 1024);

// For large responses (> 100KB)
scraper->setPoolBufferSize(512 * 1024);
```

### Timeout Optimization
```cpp
// Fast local network
scraper->setConnectionTimeout(1000);  // 1 second

// Slow international sites
scraper->setConnectionTimeout(30000);  // 30 seconds
```

### Rate Limiting
```cpp
// Limit to 1 MB/s per connection
scraper->setLimitMBytesPerSec(1.0);
```

## Best Practices

1. **Always enable metrics during development** to understand performance characteristics
2. **Start with conservative concurrency** (50-100) and increase based on metrics
3. **Monitor cache hit ratios** and adjust sizes accordingly
4. **Use HTTP/2** when possible for better multiplexing
5. **Profile before optimizing** - measure first, then optimize
6. **Consider target server limits** - respect rate limits and robots.txt
7. **Test with realistic workloads** - production patterns differ from synthetic tests

## Performance Checklist

Before deploying:
- [ ] Built with `-DCMAKE_BUILD_TYPE=Release`
- [ ] Enabled HTTP/2 multiplexing
- [ ] Configured appropriate concurrency levels
- [ ] Enabled response caching (if applicable)
- [ ] Enabled parser caching (if doing DOM operations)
- [ ] Set appropriate timeouts
- [ ] Tested with realistic workload
- [ ] Verified metrics show expected performance
- [ ] Checked memory usage under load
- [ ] Configured error handling

## Expected Performance

### Baseline (Unoptimized)
- Compiler: `-O0`
- No caching
- HTTP/1.1
- 10 concurrent connections
- **Result**: ~20-30 req/s, 100ms avg response time

### Optimized (This Implementation)
- Compiler: `-O3 -march=native -flto`
- Response + Parser caching
- HTTP/2 multiplexing
- 200 concurrent connections
- **Result**: ~100-200 req/s, 25-50ms avg response time

### Performance Gain: **3-5x improvement**

## Comparison with Other Scrapers

| Feature | HPScraper | Scrapy | Colly | Puppeteer |
|---------|-----------|--------|-------|-----------|
| Language | C++17 | Python | Go | Node.js |
| Async | libuv | Twisted | Goroutines | Async/Await |
| HTTP/2 | ✅ | ❌ | ✅ | ✅ |
| Parser | Lexbor | lxml | goquery | Chromium |
| Caching | Built-in | Middleware | Custom | Custom |
| Throughput | Very High | Medium | High | Low |
| Memory | Low | Medium | Low | Very High |
| Setup | Moderate | Easy | Easy | Easy |

## Real-World Examples

### E-commerce Product Scraping
```cpp
// 1000 product pages, extracting prices and descriptions
Concurrency: 100
Response Cache: Disabled (unique URLs)
Parser Cache: Enabled (similar structure)
Expected: 50-100 pages/sec
Memory: ~30MB
```

### News Article Monitoring
```cpp
// Checking 500 news sites every hour
Concurrency: 50
Response Cache: 5000 entries, 30min TTL
Parser Cache: 1000 entries
Expected: Cache hit ratio 40-60%
Memory: ~100MB
```

### Search Engine Indexing
```cpp
// Crawling 10,000+ diverse pages
Concurrency: 200
Response Cache: 1000 entries (recent only)
Parser Cache: 2000 entries
Expected: 100-200 pages/sec
Memory: ~60MB
```

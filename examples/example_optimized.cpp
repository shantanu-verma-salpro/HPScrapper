#pragma GCC optimize("Ofast")
#pragma GCC target("avx,avx2,fma")

#include <iostream>
#include "../src/HBscraper.hpp"

int main() {
    std::cout << "=== HPScraper Optimized Example ===\n\n";
    
    constexpr int concurrent_connections = 200;
    constexpr int max_host_connections = 10;
    
    std::unique_ptr<Async> scraper = std::make_unique<Async>(concurrent_connections, max_host_connections);
    
    // Basic settings
    scraper->setUserAgent("HPScraper-Optimized/2.0");
    scraper->setMultiplexing(true);
    scraper->setHttpVersion(HTTP::HTTP2);
    scraper->setShowRequestInfo(false);
    
    // Enable performance optimizations
    scraper->enableMetrics(true);
    scraper->enableResponseCaching(true);
    scraper->setResponseCacheSize(1000);
    scraper->setResponseCacheTTL(std::chrono::seconds(300));
    
    // Enable parser caching
    scraper->enableParserCaching(true);
    scraper->setParserCacheSize(500);
    
    std::cout << "Optimizations enabled:\n";
    std::cout << "  ✓ HTTP/2 Multiplexing\n";
    std::cout << "  ✓ Response Caching (1000 entries, 5min TTL)\n";
    std::cout << "  ✓ Parser Caching (500 entries)\n";
    std::cout << "  ✓ Request Deduplication\n";
    std::cout << "  ✓ Performance Metrics\n";
    std::cout << "  ✓ DNS Caching\n";
    std::cout << "  ✓ SSL Session Reuse\n";
    std::cout << "  ✓ TCP Keep-Alive\n";
    std::cout << "  ✓ Connection Pooling\n\n";
    
    int processedUrls = 0;
    
    scraper->onSuccess([&](const CurlEasyHandle::Response& response, Async& instance, Document& page) {
        processedUrls++;
        
        std::cout << "\n[" << processedUrls << "] Successfully fetched: " << response.url << "\n";
        std::cout << "    Response Code: " << response.responseCode << "\n";
        std::cout << "    Bytes Received: " << response.bytesRecieved << " bytes\n";
        std::cout << "    Response Time: " << (response.totalTime * 1000) << " ms\n";
        std::cout << "    HTTP Version: " << response.httpVersion << "\n";
        std::cout << "    Download Speed: " << (response.bytesPerSecondR / 1024.0 / 1024.0) << " MB/s\n";
        
        try {
            auto body = page.rootElement();
            if (body) {
                auto links = body->getElementsByTagName("a");
                if (links && links->length() > 0) {
                    std::cout << "    Found " << links->length() << " links in page\n";
                    
                    // Add first few links for crawling (depth limited)
                    if (response.depth < 1) {
                        int added = 0;
                        for (size_t i = 0; i < std::min(links->length(), size_t(3)); i++) {
                            auto link = links->item(i);
                            if (link) {
                                std::string href = link->getAttribute("href");
                                if (!href.empty() && href.find("http") == 0) {
                                    instance.addURL(href, response.depth + 1);
                                    added++;
                                }
                            }
                        }
                        if (added > 0) {
                            std::cout << "    Added " << added << " URLs to queue\n";
                        }
                    }
                }
            }
        } catch (const std::exception& e) {
            std::cerr << "    Error parsing page: " << e.what() << "\n";
        }
    });
    
    scraper->onFailure([](const CurlEasyHandle::Response& response, Async& instance) {
        std::cerr << "\nFailed to fetch: " << response.url << "\n";
    });
    
    scraper->onIdle([&](long pending, Async& instance) {
        static int idleCount = 0;
        if (++idleCount % 10 == 0) {
            std::cout << "\n[IDLE] Pending requests: " << pending 
                      << ", Queue size: " << instance.pendingUrlsQueueSize() << "\n";
        }
    });
    
    scraper->onException([](const std::exception& e, Async& instance) {
        std::cerr << "\nException encountered: " << e.what() << std::endl;
    });
    
    // Seed with initial URLs
    std::vector<std::string> seedUrls = {
        "https://www.google.com/",
        "https://www.example.com/",
    };
    
    std::cout << "Seeding with " << seedUrls.size() << " URLs...\n";
    for (const auto& url : seedUrls) {
        scraper->addURL(url, 0);
    }
    
    std::cout << "\nStarting scraper...\n";
    std::cout << "========================================\n";
    
    scraper->run();
    
    std::cout << "\n========================================\n";
    std::cout << "Scraping completed!\n\n";
    
    // Print performance metrics
    std::cout << scraper->getPerformanceMetrics() << "\n";
    
    return 0;
}

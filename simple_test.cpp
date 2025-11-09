#include"LRU.hpp"
#include"LFUCache.hpp"
#include"ARCache.hpp"
#include<iostream>
using namespace myCache;

int main() {
    // 测试 LRU 缓存
    LRUCache<int, std::string> lru(3);
    std::cout << "=== 测试 LRU 缓存 ===" << std::endl;
    lru.put(1, "one");
    lru.put(2, "two");
    lru.put(3, "three");
    
    std::string value;
    if (lru.get(1, value)) {
        std::cout << "LRU: get(1) = " << value << std::endl;
    }
    
    lru.put(4, "four");
    if (lru.get(2, value)) {
        std::cout << "LRU: get(2) = " << value << std::endl;
    }
    if (lru.get(3, value)) {
        std::cout << "LRU: get(3) = " << value << std::endl;
    }
    if (lru.get(4, value)) {
        std::cout << "LRU: get(4) = " << value << std::endl;
    }
    
    // 测试 LFU 缓存
    LFUCache<int, std::string> lfu(3, 10);
    std::cout << "\n=== 测试 LFU 缓存 ===" << std::endl;
    lfu.put(1, "one");
    lfu.put(2, "two");
    lfu.put(3, "three");
    
    if (lfu.get(1, value)) {
        std::cout << "LFU: get(1) = " << value << std::endl;
    }
    if (lfu.get(2, value)) {
        std::cout << "LFU: get(2) = " << value << std::endl;
    }
    if (lfu.get(3, value)) {
        std::cout << "LFU: get(3) = " << value << std::endl;
    }
    
    lfu.put(4, "four");
    if (lfu.get(1, value)) {
        std::cout << "LFU: get(1) = " << value << std::endl;
    }
    if (lfu.get(2, value)) {
        std::cout << "LFU: get(2) = " << value << std::endl;
    }
    if (lfu.get(3, value)) {
        std::cout << "LFU: get(3) = " << value << std::endl;
    }
    if (lfu.get(4, value)) {
        std::cout << "LFU: get(4) = " << value << std::endl;
    }
    
    // 测试 ARC 缓存
    ArcCache<int, std::string> arc(3);
    std::cout << "\n=== 测试 ARC 缓存 ===" << std::endl;
    arc.put(1, "one");
    arc.put(2, "two");
    arc.put(3, "three");
    
    if (arc.get(1, value)) {
        std::cout << "ARC: get(1) = " << value << std::endl;
    }
    if (arc.get(2, value)) {
        std::cout << "ARC: get(2) = " << value << std::endl;
    }
    if (arc.get(3, value)) {
        std::cout << "ARC: get(3) = " << value << std::endl;
    }
    
    arc.put(4, "four");
    if (arc.get(1, value)) {
        std::cout << "ARC: get(1) = " << value << std::endl;
    }
    if (arc.get(2, value)) {
        std::cout << "ARC: get(2) = " << value << std::endl;
    }
    if (arc.get(3, value)) {
        std::cout << "ARC: get(3) = " << value << std::endl;
    }
    if (arc.get(4, value)) {
        std::cout << "ARC: get(4) = " << value << std::endl;
    }
    
    return 0;
}
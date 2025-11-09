#include "LRUK.hpp"
#include <iostream>

#include <iostream>
#include "LRUK.hpp"

int main() {
    std::cout << "=== K=2 测试 ===" << std::endl;
    //容量，操作数，还有k
    myCache::LRUKCache<int, int> cache(2, 5, 2);

    std::cout << "测试1: put(1, 100)" << std::endl;
    cache.put(1, 100);
    
    std::cout << "测试2: 第1次 get(1) - 应该返回默认值(0)" << std::endl;
    std::cout << "get(1): " << cache.get(1) << " (期望: 0)" << std::endl;
    
    std::cout << "测试3: 第2次 get(1) - 应该返回100" << std::endl;
    std::cout << "get(1): " << cache.get(1) << " (期望: 100)" << std::endl;
    
    std::cout << "测试4: 第3次 get(1) - 应该返回100" << std::endl;
    std::cout << "get(1): " << cache.get(1) << " (期望: 100)" << std::endl;

    std::cout << "\n=== K=1 测试 ===" << std::endl;
    myCache::LRUKCache<int, int> cache2(2, 5, 1);
    
    std::cout << "测试5: put(2, 200) with K=1" << std::endl;
    cache2.put(2, 200);
    
    std::cout << "测试6: get(2) with K=1 - 应该直接返回200" << std::endl;
    std::cout << "get(2): " << cache2.get(2) << " (期望: 200)" << std::endl;

    std::cout << "\n=== 多键测试 ===" << std::endl;
    myCache::LRUKCache<int, int> cache3(3, 10, 2);
    
    std::cout << "测试7: 多个put操作" << std::endl;
    cache3.put(10, 1000);
    cache3.put(20, 2000);
    cache3.put(30, 3000);
    
    std::cout << "测试8: 部分键访问" << std::endl;
    std::cout << "get(10): " << cache3.get(10) << " (期望: 0)" << std::endl;
    std::cout << "get(20): " << cache3.get(20) << " (期望: 0)" << std::endl;
    
    std::cout << "测试9: 再次访问键10" << std::endl;
    std::cout << "get(10): " << cache3.get(10) << " (期望: 1000)" << std::endl;

    return 0;
}
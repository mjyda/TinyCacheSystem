#include <iostream>
#include <string>
#include <vector>
#include <cassert>
#include <chrono>
#include <random>
#include "ARCache.hpp"

using namespace myCache;

void testBasicFunctionality() {
    std::cout << "=== 测试基本功能 ===" << std::endl;
    //主缓存5，幽灵容量2
    ArcCache<int, std::string> cache(5, 2);

    // 测试插入和获取
    std::cout << "插入键值对..." << std::endl;
    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");

    std::string value;
    bool result;

    std::cout << "测试获取键1..." << std::endl;
    result = cache.get(1, value);
    std::cout << "获取结果: " << result << ", 值: " << value << std::endl;
    assert(result && value == "one");

    std::cout << "测试获取键2..." << std::endl;
    result = cache.get(2, value);
    std::cout << "获取结果: " << result << ", 值: " << value << std::endl;
    assert(result && value == "two");

    std::cout << "测试获取键3..." << std::endl;
    result = cache.get(3, value);
    std::cout << "获取结果: " << result << ", 值: " << value << std::endl;
    assert(result && value == "three");

    // 测试不存在的键
    std::cout << "测试获取不存在的键4..." << std::endl;
    result = cache.get(4, value);
    std::cout << "获取结果: " << result << std::endl;
    assert(!result);

    std::cout << "缓存大小: " << cache.size() << std::endl;
    cache.printStatus();
    std::cout << "基本功能测试通过!" << std::endl;
}

void testSimpleCase() {
    std::cout << "\n=== 简单测试 ===" << std::endl;

    ArcCache<int, std::string> cache(2, 2);

    // 简单测试插入和获取
    cache.put(1, "one");

    std::string value;
    bool result = cache.get(1, value);
    std::cout << "获取键1: " << result << ", 值: " << value << std::endl;

    assert(result);
    assert(value == "one");

    std::cout << "简单测试通过!" << std::endl;
}

void testCapacityLimitAndEviction() {
    std::cout << "\n=== 容量限制和驱逐 ===" << std::endl;

    ArcCache<int, std::string> cache(3, 2);

    // 插入超过容量的元素
    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");
    cache.put(4, "four"); // 应该被驱逐

    std::cout << "插入4个元素后状态:" << std::endl;
    cache.printStatus();

    // 缓存大小应该不超过容量
    assert(cache.size() <= 3);

    std::cout << "容量限制和驱逐测试通过!" << std::endl;
}

void testLFUPromotion() {
    std::cout << "\n=== 测试LFU提升 ===" << std::endl;

    ArcCache<int, std::string> cache(6, 3); // 阈值为3

    // 插入元素
    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");
    cache.put(4, "four");

    std::cout << "初始状态:" << std::endl;
    cache.printStatus();

    // 多次访问键1和2，使其达到提升阈值(3)
    std::string value;
    cache.get(1, value);
    cache.get(1, value);
    cache.get(1, value); // 第3次访问，应该提升到LFU

    cache.get(2, value);
    cache.get(2, value);
    cache.get(2, value); // 第3次访问，应该提升到LFU

    std::cout << "多次访问键1和2状态:" << std::endl;
    cache.printStatus();

    std::cout << "LFU提升测试通过!" << std::endl;
}

void testRemoveFunctionality() {
    std::cout << "\n=== 测试删除功能 ===" << std::endl;

    ArcCache<int, std::string> cache(5, 2);

    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");
    //调试断言，用于在开发阶段验证程序逻辑的正确性,不满足的话就程序终止，并且报错
    assert(cache.size() == 3);

    // 删除存在的键
    cache.remove(2);
    assert(cache.size() == 2);

    // 删除不存在的键
    cache.remove(99);
    assert(cache.size() == 2);

    std::string value;
    assert(!cache.get(2, value)); // 应该找不到
    assert(cache.get(1, value) && value == "one"); // 应该还存在

    std::cout << "删除功能测试通过!" << std::endl;
}

int main() {
    try {
        std::cout << "开始测试 ARC Cache 实现" << std::endl;
        std::cout << "========================================" << std::endl;

        testSimpleCase();
        testBasicFunctionality();
        testCapacityLimitAndEviction();
        testLFUPromotion();
        testRemoveFunctionality();

        std::cout << "\n========================================" << std::endl;
        std::cout << "所有测试通过! ARC缓存实现正常工作" << std::endl;
        return 0;
    }
    catch (const std::exception& e) {
        std::cerr << "测试过程中发生异常: " << e.what() << std::endl;
        return 1;
    }
}
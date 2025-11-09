 #ifndef __LRUK_HPP__
#define __LRUK_HPP__

#include<iostream>
#include<memory>
#include<unordered_map>
#include<list>
#include"LRU.hpp"

namespace myCache {
    template<class Key, class Value>
    class LRUKCache {
    public:
        LRUKCache(size_t capacity, size_t historyCapacity, int k) :
            _k(k),
            _mainCache(std::unique_ptr<LRUCache<Key, Value>>(new LRUCache<Key, Value>(capacity))),
            _historyCapacity(historyCapacity)
        {}
//会增加访问计数
        Value get(Key key) {
            // 1. 先从主缓存中获取
            Value value{};
            if (_mainCache->get(key, value)) {
                return value;
            }

            // 2. 检查历史访问记录
            auto historyIt = _accessHistory.find(key);
            if (historyIt != _accessHistory.end()) {
                // 已存在历史记录，增加访问计数
                int newCount = ++(historyIt->second.first);
                // 指向频率链表中位置的迭代器
                // 更新访问顺序
                _accessOrder.erase(historyIt->second.second);
                _accessOrder.push_back(key);
                historyIt->second.second = --_accessOrder.end();

                // 达到K次访问，将值从历史值映射移到主缓存
                if (newCount >= _k) {
                    auto valueIt = _historyValueMap.find(key);
                    if (valueIt != _historyValueMap.end()) {
                        Value historyValue = valueIt->second;
                        _mainCache->put(key, historyValue);
                        //从历史记录里面消除
                        _accessHistory.erase(historyIt);
                        _accessOrder.remove(key);
                        _historyValueMap.erase(valueIt);
                        // 从主缓存获取确保返回正确值
                        _mainCache->get(key, value);
                        return value;
                    }
                }
            }
            else {
                // 新的历史记录
                auto valueIt = _historyValueMap.find(key);
                if (valueIt != _historyValueMap.end()) {
                    // 为新的历史记录设置初始访问次数为1
                    _accessOrder.push_back(key);
                    auto orderIt = --_accessOrder.end();
                    _accessHistory[key] = std::make_pair(1, orderIt);

                    // 检查是否达到K值，特殊情况K=1时直接提升
                    if (1 >= _k) {
                        Value historyValue = valueIt->second;
                        _mainCache->put(key, historyValue);
                        _accessHistory.erase(key);
                        _accessOrder.remove(key);
                        _historyValueMap.erase(valueIt);
                        // 从主缓存获取确保返回正确值
                        _mainCache->get(key, value);
                        return value;
                    }

                    // 历史记录过多时进行淘汰
                    if (_accessHistory.size() > _historyCapacity) {
                        evictOldestHistory();
                    }
                }
            }

            return Value{};  // 在缓存中或未达到K次访问，返回默认值
        }
//不增加访问计数
        void put(Key key, Value value) {
            // put操作只保存值到历史值映射，不增加访问计数
            _historyValueMap[key] = value;
            
            // 检查是否已经在主缓存中，如果在则更新值
            Value temp{};
            if (_mainCache->get(key, temp)) {
                _mainCache->put(key, value);
                return;
            }
            
            // put操作不创建历史记录，只有get操作才创建历史记录
            // put操作也不进行历史记录淘汰
        }
        
        void remove(Key key) {
            _historyValueMap.erase(key);
            _accessHistory.erase(key);
            _accessOrder.remove(key);
        }

    private:
        // 淘汰最老的历史记录
        void evictOldestHistory() {
            if (!_accessOrder.empty()) {
                Key oldestKey = _accessOrder.front();
                _accessHistory.erase(oldestKey);
                _accessOrder.pop_front();
            }
        }

        int _k;
        size_t _historyCapacity;
        std::unique_ptr<LRUCache<Key, Value>> _mainCache;

        // 历史记录结构，维护访问顺序和计数
        std::list<Key> _accessOrder;  // 维护访问顺序（从旧到新）
        //iterator - 指向该键在_accessOrder中的位置，int访问频率计数
        std::unordered_map<Key, std::pair<int, typename std::list<Key>::iterator>> _accessHistory;
        //两个相互配合使用
        
        // 存储历史值映射
        std::unordered_map<Key, Value> _historyValueMap;
    };
}
#endif // !__LRUK_HPP__
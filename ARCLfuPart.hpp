#ifndef __ARC_LFU_PART_HPP__
#define __ARC_LFU_PART_HPP__

#include<iostream>
#include<unordered_map>
#include<map>
#include<list>
#include<mutex>
#include<memory>
#include<vector>
#include<limits>
#include"ARCacheNode.hpp"

namespace myCache {
    template<class Key, class Value>
    class ARCLfuPart {
    public:
    //和前面的都大差不差
        typedef ArcNode<Key, Value> NodeType;
        typedef std::shared_ptr<NodeType> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;
        typedef std::map<size_t, std::list<NodePtr>> FreqMap;//频率到节点的映射

    private:
        size_t _capacity;
        size_t _ghostCapacity;
        size_t _minFreq;
        mutable std::mutex _mutex;

        //主缓存，幽灵列表，频率列表
        NodeMap _mainCache;
        NodeMap _ghostCache;
        FreqMap _freqMap;
        //指向幽灵队的头指针和尾指针
        NodePtr _ghostHead;
        NodePtr _ghostTail;

        //当键存在时候，更新其值，并增加访问频率
        bool updateExistingNode(NodePtr node, const Value& value) {
            node->setValue(value);
            updateNodeFrequency(node);
            return true;
        }

        //添加新的节点，性能优化和避免不必要的拷贝操作
        bool addNewNode(const Key& key, const Value& value) {
            // 缓存已满需要驱逐
            if (_capacity > 0 && _mainCache.size() >= _capacity) {
                evictLeastFrequent();
            }

            NodePtr newNode = std::make_shared<NodeType>(key, value);
            _mainCache[key] = newNode;

            // 添加到频率为1的链表
            _freqMap[1].push_back(newNode);
            // 新节点访问频率初始设置为1
            _minFreq = 1;
            return true;
        }
        //更新访问频率操作
        void updateNodeFrequency(NodePtr node) {
            size_t oldFreq = node->getAccessCount();
            node->increaseAccessCount();
            size_t newFreq = node->getAccessCount();

            // 从原频率链表中移除
            auto freqIt = _freqMap.find(oldFreq);
            if (freqIt != _freqMap.end()) {
                //这个返回的是一个NodePtr
                auto& oldList = freqIt->second;
                // 遍历找到该节点并移除
                for (auto it = oldList.begin(); it != oldList.end(); ++it) {
                    if (*it == node) {
                        oldList.erase(it);
                        break;
                    }
                }

                // 如果原频率链表为空，删除该频率项
                if (oldList.empty()) {
                    _freqMap.erase(freqIt);
                }
            }

            // 添加到新频率链表
            _freqMap[newFreq].push_back(node);

            // 更新最小频率
            if (oldFreq == _minFreq && _freqMap.find(oldFreq) == _freqMap.end()) {
                if (_freqMap.empty()) {
                    _minFreq = 0;
                }
                else {
                    _minFreq = _freqMap.begin()->first;
                }
            }
        }
        //去除最小值的操作
        void evictLeastFrequent() {
            if (_freqMap.empty()) return;

            // 确保_minFreq指向一个有效的非空频率链表
            //用于查找下一个有效的最小频率，找到了就进行_minFreq的加一操作
            while (_minFreq > 0 &&(_freqMap.find(_minFreq) == _freqMap.end() ||_freqMap[_minFreq].empty())) {
                _minFreq++;
            }

            // 如果_minFreq超出范围，从头开始查找
            if (_freqMap.find(_minFreq) == _freqMap.end() || _freqMap[_minFreq].empty()) {
                if (_freqMap.empty()) return;
                _minFreq = _freqMap.begin()->first;
            }

            auto freqIt = _freqMap.find(_minFreq);
            if (freqIt == _freqMap.end() || freqIt->second.empty()) {
                return;
            }

            auto& minFreqList = freqIt->second;

            // 驱逐未访问的节点（链表前端）
            NodePtr leastNode = minFreqList.front();
            minFreqList.pop_front();

            // 如果频率链表为空，删除该频率项
            if (minFreqList.empty()) {
                _freqMap.erase(freqIt);
                // 更新最小频率
                if (!_freqMap.empty()) {
                    _minFreq = _freqMap.begin()->first;
                }
                else {
                    _minFreq = 0;
                }
            }

            // 将节点添加到ghost缓存
            if (_ghostCapacity > 0) {
                addToGhost(leastNode);
            }

            // 从主缓存映射中移除
            _mainCache.erase(leastNode->getKey());
        }
        //从幽灵列表里面移除
        void removeFromGhost(NodePtr node) {
            //转成shared_ptr引用计数操作
            auto prev = node->_prev.lock();
            auto next = node->_next.lock();
            if (prev) {
                prev->_next = node->_next;
            }
            if (next) {
                next->_prev = node->_prev;
            }
            node->setInGhost(false);
        }
        //当主缓存满，需要淘汰节点的时候调用这个节点数据
        void addToGhost(NodePtr node) {
            // ghost缓存已满，移除最旧的
            if (_ghostCapacity > 0 && _ghostCache.size() >= _ghostCapacity) {
                removeOldestGhost();
            }

            // 只有当ghost缓存容量大于0时才添加
            if (_ghostCapacity > 0) {
                // 将节点状态设置为ghost节点
                node->setInGhost(true);
                // 保留原始值，不设置为默认值
                // 添加到ghost链表头部
                auto firstReal = _ghostHead->_next.lock();
                node->_next = _ghostHead->_next;
                node->_prev = _ghostHead;
                _ghostHead->_next = node;
                if (firstReal) {
                    firstReal->_prev = node;
                }
                // 添加到ghost缓存映射
                _ghostCache[node->getKey()] = node;
            }
        }
        //移除老的幽灵缓存，幽灵缓存也满了，需要添加新的幽灵缓存节点
        void removeOldestGhost() {
            NodePtr oldestGhost = _ghostTail->_prev.lock();
            if (!oldestGhost || oldestGhost == _ghostHead) return;

            // 从ghost链表移除
            removeFromGhost(oldestGhost);

            // 从ghost缓存映射中移除
            _ghostCache.erase(oldestGhost->getKey());
        }

    public:
        void evictToGhost() {
            //自动申请，自动释放操作，保证了原子操作，不会导致错误数据，不竞争，确保多线程下数据的安全访问
            std::lock_guard<std::mutex> lock(_mutex);
            if (_mainCache.size() > 0) {
                evictLeastFrequent();
            }
        }
        //禁止隐式转换
        //初始化缓存，创建幽灵链表的哨兵节点（头尾节点），建立双向链表结构。
        explicit ARCLfuPart(size_t capacity, size_t ghostCapacity)
            : _capacity(capacity)
            , _ghostCapacity(ghostCapacity)
            , _minFreq(0)
            , _ghostHead(std::make_shared<NodeType>())
            , _ghostTail(std::make_shared<NodeType>()) {
            _ghostHead->_next = _ghostTail;//初始化操作，是正确的，后续插入节点，实在里面进行，不用在考虑边界处理情况
            _ghostTail->_prev = _ghostHead;
        }

        bool put(const Key& key, const Value& value) {
            if (_capacity == 0) {
                return false;
            }
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if (it != _mainCache.end()) {
                return updateExistingNode(it->second, value);
            }
            return addNewNode(key, value);
        }

        bool get(const Key& key, Value& value) {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if (it != _mainCache.end()) {
                updateNodeFrequency(it->second);
                value = it->second->getValue();
                return true;
            }
            return false;
        }
        //相同功能的两个版本，一个对内部使用（已经有锁)，一个对外部使用(多线程的操作)
        bool containWithoutLock(const Key& key) const {
            return _mainCache.find(key) != _mainCache.end();
        }

        bool contain(const Key& key) const {
            std::lock_guard<std::mutex> lock(_mutex);
            return containWithoutLock(key);
        }

        bool checkGhost(const Key& key, Value& value) {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _ghostCache.find(key);
            if (it != _ghostCache.end()) {
                value = it->second->getValue();
                removeFromGhost(it->second);
                _ghostCache.erase(key);
                return true;
            }
            return false;
        }
        //从主缓存里面去除
        bool removeFromMain(const Key& key) {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if (it != _mainCache.end()) {
                NodePtr node = it->second;
                _mainCache.erase(it);

                // 从频率映射中移除
                size_t freq = node->getAccessCount();
                auto freqIt = _freqMap.find(freq);
                if (freqIt != _freqMap.end()) {
                    auto& freqList = freqIt->second;
                    for (auto listIt = freqList.begin(); listIt != freqList.end(); ++listIt) {
                        if (*listIt == node) {
                            freqList.erase(listIt);
                            break;
                        }
                    }
                    if (freqList.empty()) {
                        _freqMap.erase(freqIt);
                    }
                }

                // 更新最小频率
                if (_freqMap.empty()) {
                    _minFreq = 0;
                }
                else if (freq == _minFreq && _freqMap.find(freq) == _freqMap.end()) {
                    _minFreq = _freqMap.begin()->first;
                }
                return true;
            }
            return false;
        }

        NodePtr getNode(const Key& key) {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if (it != _mainCache.end()) {
                return it->second;
            }
            return nullptr;
        }

        size_t getGhostSize() const {
            std::lock_guard<std::mutex> lock(_mutex);
            return _ghostCache.size();
        }

        void setCapacity(size_t capacity) {
            std::lock_guard<std::mutex> lock(_mutex);
            _capacity = capacity;
            while (_mainCache.size() > _capacity) {
                evictLeastFrequent();
            }
        }

        size_t getCapacity() const {
            std::lock_guard<std::mutex> lock(_mutex);
            return _capacity;
        }

        size_t size() const {
            std::lock_guard<std::mutex> lock(_mutex);
            return _mainCache.size();
        }
    };

}
#endif // !__ARC_LFU_PART_HPP__
#ifndef __ARCLRU_PART_HPP__
#define __ARCLRU_PART_HPP__

#include<iostream>
#include<memory>
#include<vector>
#include<unordered_map>
#include<mutex>
#include"ARCacheNode.hpp"

namespace myCache {
    template<class Key, class Value>
    class ArcLruPart {
    public:
        typedef ArcNode<Key, Value> NodeType;
        typedef std::shared_ptr<NodeType> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;

    private:
        size_t _capacity;
        size_t _ghostCapacity;
        mutable std::mutex _mutex;
        NodeMap _mainCache;
        NodeMap _ghostCache;
        NodePtr _mainHead;
        NodePtr _mainTail;
        NodePtr _ghostHead;
        NodePtr _ghostTail;

        bool updateExistingNode(NodePtr node, const Value& value) {
            node->setValue(value);
            moveToFront(node, _mainHead);
            node->increaseAccessCount();
            return true;
        }

        bool addNewNode(const Key& key, const Value& value) {
            // 缓存已满需要驱逐
            if (_capacity > 0 && _mainCache.size() >= _capacity) {
                evictLeastRecent();
            }

            NodePtr newNode = std::make_shared<NodeType>(key, value);
            _mainCache[key] = newNode;
            addToFront(newNode, _mainHead);
            return true;
        }

        void moveToFront(NodePtr node, NodePtr head) {
            // 从当前位置移除
            removeFromList(node);
            // 添加到头部
            addToFront(node, head);
        }

        void addToFront(NodePtr node, NodePtr head) {
            if (!node || !head) return;

            auto firstReal = head->_next.lock();
            node->_next = head->_next;
            node->_prev = head;
            head->_next = node;
            if (firstReal) {
                firstReal->_prev = node;
            }
        }

        void removeFromList(NodePtr node) {
            if (!node) return;
            // 减少引用计数的，方便智能指针进行管理内存
            auto prev = node->_prev.lock();
            auto next = node->_next.lock();
            if (prev) {
                prev->_next = node->_next;
            }
            if (next) {
                next->_prev = node->_prev;
            }

            // 重置节点前后指针，打破循环引用，确保正确释放
            node->_prev.reset();
            node->_next.reset();
        }
        //  移除最少访问的节点
        void evictLeastRecent() {
            if (!_mainTail) return;

            NodePtr leastRecent = _mainTail->_prev.lock();
            if (!leastRecent || leastRecent == _mainHead) return;

            // 从主缓存移除
            removeFromList(leastRecent);

            // 添加到ghost缓存
            addToGhost(leastRecent);

            // 从主缓存映射中移除
            _mainCache.erase(leastRecent->getKey());
        }

        void addToGhost(NodePtr node) {
            if (!node) return;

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
                auto firstGhost = _ghostHead->_next.lock();
                //双向链表的插入操作
                node->_next = _ghostHead->_next;
                node->_prev = _ghostHead;
                _ghostHead->_next = node;
                if (firstGhost) {
                    firstGhost->_prev = node;
                }

                // 添加到ghost缓存映射
                _ghostCache[node->getKey()] = node;
            }
        }

        void removeOldestGhost() {
            if (!_ghostTail) return;

            NodePtr oldestGhost = _ghostTail->_prev.lock();
            if (!oldestGhost || oldestGhost == _ghostHead) return;

            // 从ghost链表移除
            removeFromList(oldestGhost);

            // 重置ghost状态
            oldestGhost->setInGhost(false);

            // 从ghost缓存映射中移除
            _ghostCache.erase(oldestGhost->getKey());
        }

    public:
        void evictToGhost() {
            std::lock_guard<std::mutex> lock(_mutex);
            if (_mainCache.size() > 0) {
                evictLeastRecent();
            }
        }

        explicit ArcLruPart(size_t capacity, size_t ghostCapacity)
            : _capacity(capacity)
            , _ghostCapacity(ghostCapacity) {
            // 初始化头尾节点
            _mainHead = std::make_shared<NodeType>();
            _mainTail = std::make_shared<NodeType>();
            _ghostHead = std::make_shared<NodeType>();
            _ghostTail = std::make_shared<NodeType>();

            // 初始化主缓存链表
            _mainHead->_next = _mainTail;
            _mainTail->_prev = _mainHead;

            // 初始化ghost链表
            _ghostHead->_next = _ghostTail;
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
                NodePtr node = it->second;
                moveToFront(node, _mainHead);
                node->increaseAccessCount();
                value = node->getValue();
                return true;
            }
            return false;
        }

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
                removeFromList(it->second);
                it->second->setInGhost(false);
                _ghostCache.erase(key);
                return true;
            }
            return false;
        }

        bool removeFromMain(const Key& key) {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _mainCache.find(key);
            if (it != _mainCache.end()) {
                removeFromList(it->second);
                _mainCache.erase(it);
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
                evictLeastRecent();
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
#endif // !__ARCLRU_PART_HPP__
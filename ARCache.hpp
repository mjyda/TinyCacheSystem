#ifndef __ARC_CACHE_HPP__
#define __ARC_CACHE_HPP__

#include<iostream>
#include<memory>
#include<limits>
#include"ARCLRUPart.hpp"
#include"CachePolicy.hpp"
#include"ARCLfuPart.hpp"

namespace myCache {
    template<class Key, class Value>
    class ArcCache :public CachePolicy<Key, Value>
    {
    private:
        size_t _capacity;
        size_t _transformThreshold;
        std::unique_ptr<ArcLruPart<Key, Value>> _lruPart;
        std::unique_ptr<ARCLfuPart<Key, Value>> _lfuPart;
        size_t _p; // 目标LRU分区大小

        // 检查ghost缓存并调整分区大小
        void checkGhostCachesAndAdjust(const Key& key, const Value* value = nullptr) {
            Value tempValue{};
            bool inLruGhost = _lruPart->checkGhost(key, tempValue);
            bool inLfuGhost = _lfuPart->checkGhost(key, tempValue);

            if (inLruGhost) {
                // 在LRU ghost缓存中找到该key，增加p值并重新插入
                _p = std::min(_p + 1, _capacity);
                std::cout << "Found key " << key << " in LRU ghost, increasing p to " << _p << std::endl;

                // 重新插入到LRU
                if (value) {
                    _lruPart->put(key, *value);
                }
                else {
                    _lruPart->put(key, tempValue);
                }
                return; // 找到并重新插入后直接返回
            }
            else if (inLfuGhost) {
                // 在LFU ghost缓存中找到该key，减少p值并重新插入
                _p = std::max(_p - 1, size_t(0));
                std::cout << "Found key " << key << " in LFU ghost, decreasing p to " << _p << std::endl;

                // 重新插入到LFU
                if (value) {
                    _lfuPart->put(key, *value);
                }
                else {
                    _lfuPart->put(key, tempValue);
                }
                return; // 找到并重新插入后直接返回
            }

            // 应用新的分区大小
            applyPartitionSizes();
        }

        void applyPartitionSizes() {
            size_t lruTarget = _p;
            size_t lfuTarget = (_capacity >= _p) ? _capacity - _p : 0;

            _lruPart->setCapacity(lruTarget);
            _lfuPart->setCapacity(lfuTarget);
        }

        // 提升到LFU分区
        void promoteToLfu(const Key& key, const Value& value) {
            // 从LRU分区移除并添加到LFU
            if (_lruPart->removeFromMain(key)) {
                _lfuPart->put(key, value);
                std::cout << "Promoted key " << key << " from LRU to LFU" << std::endl;
            }
        }

        // 统一驱逐逻辑
        void ensureCapacity() {
            size_t totalSize = _lruPart->size() + _lfuPart->size();
            if (totalSize >= _capacity && _capacity > 0) {
                // 需要驱逐
                if (_lruPart->size() > 0 && (_lruPart->size() > _p || _lfuPart->size() == 0)) {
                    // 从LRU驱逐
                    std::cout << "Evicting from LRU" << std::endl;
                    _lruPart->evictToGhost();
                }
                else if (_lfuPart->size() > 0) {
                    // 从LFU驱逐
                    std::cout << "Evicting from LFU" << std::endl;
                    _lfuPart->evictToGhost();
                }
            }
        }

    public:
        explicit ArcCache(size_t capacity = 10, size_t transformThreshold = 2)
            : _capacity(capacity)
            , _transformThreshold(transformThreshold)
            , _p(capacity / 2) {
            if (_capacity == 0) {
                _lruPart = std::unique_ptr<ArcLruPart<Key, Value>>(new ArcLruPart<Key, Value>(0, 0));
                _lfuPart = std::unique_ptr<ARCLfuPart<Key, Value>>(new ARCLfuPart<Key, Value>(0, 0));
            }
            else {
                // 初始化缓存部分容量
                size_t ghostCapacity = capacity;
                _lruPart = std::unique_ptr<ArcLruPart<Key, Value>>(new ArcLruPart<Key, Value>(_p, ghostCapacity));
                _lfuPart = std::unique_ptr<ARCLfuPart<Key, Value>>(new ARCLfuPart<Key, Value>(_capacity - _p, ghostCapacity));
            }
            std::cout << "ARC Cache initialized with capacity " << _capacity
                << ", transform threshold " << _transformThreshold
                << ", initial p = " << _p << std::endl;
        }

        ~ArcCache() override = default;

        void put(Key key, Value value) override {
            if (_capacity == 0) return;

            std::cout << "PUT key: " << key << ", value: " << value << std::endl;

            // 检查ghost缓存并调整p值，value指针用于可能的重新插入
            checkGhostCachesAndAdjust(key, &value);

            // 先检查LFU分区是否已存在
            if (_lfuPart->contain(key)) {
                std::cout << "Key " << key << " found in LFU, updating" << std::endl;
                _lfuPart->put(key, value);
                return;
            }

            // 检查LRU分区是否已存在
            if (_lruPart->contain(key)) {
                std::cout << "Key " << key << " found in LRU, updating" << std::endl;
                _lruPart->put(key, value);

                // 检查是否需要提升到LFU
                auto node = _lruPart->getNode(key);
                if (node && node->getAccessCount() >= _transformThreshold) {
                    promoteToLfu(key, value);
                }
                return;
            }

            // 创建新节点，确保有空间
            std::cout << "Key " << key << " is new, ensuring capacity" << std::endl;
            ensureCapacity();

            // 添加到LRU
            std::cout << "Adding key " << key << " to LRU" << std::endl;
            _lruPart->put(key, value);

            printStatus();
        }

        bool get(Key key, Value& value) override {
            if (_capacity == 0) return false;

            std::cout << "GET key: " << key << std::endl;

            // 检查ghost缓存并调整p值
            bool inLruGhost = _lruPart->checkGhost(key, value);
            bool inLfuGhost = _lfuPart->checkGhost(key, value);

            if (inLruGhost) {
                // 在LRU ghost缓存中找到该key，增加p值并重新插入
                _p = std::min(_p + 1, _capacity);
                std::cout << "Found key " << key << " in LRU ghost, increasing p to " << _p << std::endl;

                // 重新插入到LRU，使用传入的value
                _lruPart->put(key, value);
                
                // 直接返回，因为已经重新插入
                std::cout << "Key " << key << " reinserted from ghost, value: " << value << std::endl;
                return true;
            }
            else if (inLfuGhost) {
                // 在LFU ghost缓存中找到该key，减少p值并重新插入
                _p = std::max(_p - 1, size_t(0));
                std::cout << "Found key " << key << " in LFU ghost, decreasing p to " << _p << std::endl;

                // 重新插入到LFU，使用传入的value
                _lfuPart->put(key, value);
                
                // 直接返回，因为已经重新插入
                std::cout << "Key " << key << " reinserted from ghost, value: " << value << std::endl;
                return true;
            }

            // 应用新的分区大小
            applyPartitionSizes();

            // 在LFU中查找
            if (_lfuPart->get(key, value)) {
                std::cout << "Key " << key << " found in LFU, value: " << value << std::endl;
                return true;
            }

            // 在LRU中查找
            if (_lruPart->get(key, value)) {
                std::cout << "Key " << key << " found in LRU, value: " << value << std::endl;
                // 检查是否需要提升到LFU
                auto node = _lruPart->getNode(key);
                if (node && node->getAccessCount() >= _transformThreshold) {
                    promoteToLfu(key, value);
                }
                return true;
            }

            std::cout << "Key " << key << " not found in cache" << std::endl;
            return false;
        }

        Value get(Key key) override {
            Value value{};
            get(key, value);
            return value;
        }

        void remove(Key key) override {
            bool removed = _lruPart->removeFromMain(key);
            if (!removed) {
                removed = _lfuPart->removeFromMain(key);
            }
            if (removed) {
                std::cout << "Removed key " << key << " from cache" << std::endl;
            }
            else {
                std::cout << "Key " << key << " not found for removal" << std::endl;
            }
            // removed;
        }

        void printStatus() const {
            std::cout << "=== ARC Cache Status ===" << std::endl;
            std::cout << "  Total Capacity: " << _capacity << std::endl;
            std::cout << "  Target P: " << _p << std::endl;
            std::cout << "  LRU Capacity: " << _lruPart->getCapacity() << ", Size: " << _lruPart->size() << std::endl;
            std::cout << "  LFU Capacity: " << _lfuPart->getCapacity() << ", Size: " << _lfuPart->size() << std::endl;
            std::cout << "  LRU Ghost Size: " << _lruPart->getGhostSize() << std::endl;
            std::cout << "  LFU Ghost Size: " << _lfuPart->getGhostSize() << std::endl;
            std::cout << "  Total Size: " << (_lruPart->size() + _lfuPart->size()) << std::endl;
            std::cout << "=========================" << std::endl;
        }

        size_t getLruSize() const {
            return _lruPart->size();
        }

        size_t getLfuSize() const {
            return _lfuPart->size();
        }

        size_t size() const {
            return _lruPart->size() + _lfuPart->size();
        }

        size_t getCapacity() const {
            return _capacity;
        }

        size_t getP() const {
            return _p;
        }
    };

}
#endif // !__ARC_CACHE_HPP__
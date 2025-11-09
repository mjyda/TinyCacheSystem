 #ifndef  __HASHLFUCACHE_HPP__
#define  __HASHLFUCACHE_HPP__

#include<iostream>
#include<memory>
#include<unordered_map>
#include<mutex>
#include<climits>
#include<vector>
#include<thread>
#include<cmath>
#include"LFUCache.hpp"

namespace myCache {

    template <class Key,class Value>
    class HashLFUCache {
    private:
        size_t Hash(Key key) {
            std::hash<Key> hashFunc;
            return hashFunc(key);
        }
        
        //构造函数
    public:
    //size_t 是一个无符号整数类型，用于表示对象的大小（以字节为单位）和数组的索引。
    //它的具体大小（位数）是由编译器和目标平台决定的，但保证足以表示该平台上任何可能对象的最大尺寸。
    //容量，分片，访问次数
        HashLFUCache(size_t capacity, int sliceNum, int maxAverageNum = 10) 
           	:_capacity(capacity),
			_slickeNum(sliceNum>0?sliceNum:std::thread::hardware_concurrency())
        {
            //获取cpu的核心数来作为分片数，这样可以更好的检测性能
            //使用浮点数除法，然后上取整，确保每一个分片都可以容纳一个元素
            size_t sliceSize = std::ceil(_capacity / static_cast<double>(_slickeNum));
            for (int i = 0; i < _slickeNum; i++) {
                //通过将缓存分成不同的分片，提高效率，减少锁的竞争
                //使用emplace_back可以方便利用和构造
                _LFUSliceCaches.emplace_back(std::unique_ptr<LFUCache<Key, Value>>(new LFUCache<Key, Value>(sliceSize, maxAverageNum)));
            }

        }
    
        void put(Key key, Value value) {
            //哈希函数，计算存放的位置
            size_t sliceIndex = Hash(key) % _slickeNum;
            _LFUSliceCaches[sliceIndex]->put(key, value);
        }
        
        bool get(Key key, Value& value) {
            size_t sliceIndex = Hash(key) % _slickeNum;
            return _LFUSliceCaches[sliceIndex]->get(key, value);
        }
        //获取key对应的value值
        Value get(Key key) {
            Value value{};  // 修改确保初始化
            get(key, value);
            return value;
        }
        
        //缓存清理，也就是打扫卫生
        void purge() {
            for (auto& cache : _LFUSliceCaches) {
                cache->purge();
            }
        }

    private:
        size_t _capacity;//缓存容量
        int _slickeNum;//分片数量
        
        std::vector<std::unique_ptr<LFUCache<Key, Value>>> _LFUSliceCaches;//分片LFU缓存
    };

}

#endif // __HASHLFUCACHE_HPP__
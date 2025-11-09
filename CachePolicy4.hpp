#ifndef __CACHEPOLICY_HPP__
#define __CACHEPOLICY_HPP__

#include<iostream>
#include<memory>
#include<unordered_map>
#include<mutex>

namespace myCache {
    template<class Key, class Value>
    class CachePolicy {
    public:
        virtual ~CachePolicy() = default;
        // 添加虚接口
        virtual void put(Key key, Value value) = 0;
        // key是传入的key，value是输出的value引用 | 读取成功返回true
        virtual bool get(Key key, Value& value) = 0;
        // 删除成功找到key并直接返回true
        virtual bool remove(Key key) = 0;
    };
}
#endif // !__CACHEPOLICY_HPP__
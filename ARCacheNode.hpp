#ifndef __ARC_CACHE_NODE_HPP__
#define __ARC_CACHE_NODE_HPP__

#include<memory>
// 提供智能指针和内存管理的头文件
namespace myCache {

    template<class Key, class Value>
    class ArcNode {
    //友元类的数据设计，运行这个直接访问私有的成员变量
        template<class K, class V>
        friend class ArcLruPart;
        template<class K, class V>
        friend class ARCLfuPart;
        template<class K, class V>
        friend class ArcCache;

    private:
    // 成员属性
        Key _key;
        Value _value;
        size_t _accessCount;
        std::weak_ptr<ArcNode> _prev;//防止循环引用，所以改的时候要进行变换，lock，将weak_ptr改成shared_ptr
        std::weak_ptr<ArcNode> _next;
        bool _inGhost; // 标识节点是否在ghost缓存中

    public:
    //基本方法
    //不在幽灵队列之中
        ArcNode() : _accessCount(0), _inGhost(false) {}
        ArcNode(Key key, Value value) : _key(key), _value(value), _accessCount(1), _inGhost(false) {}

        Key getKey() const {
            return _key;
        }
        //常量成员函数，也就是只能看，不能动
        Value getValue() const {
            return _value;
        }

        size_t getAccessCount() const {
            return _accessCount;
        }

        void setValue(Value value) {
            _value = value;
        }

        void increaseAccessCount() {
            _accessCount++;
        }

        bool isInGhost() const {
            return _inGhost;
        }

        void setInGhost(bool inGhost) {
            _inGhost = inGhost;
        }
    };

}
#endif // !__ARC_CACHE_NODE_HPP__
 #ifndef __CACHEPOLICY_HPP__
#define __CACHEPOLICY_HPP__

namespace myCache {
    template<class Key, class Value>
    class CachePolicy {
    public:
    //后面继承的类，要重新写这个虚函数，更像是一个标准，不可以缺少的标准
    //析构函数，增加，读取（两个一个是bool，表示是否能读取）如果能读取则就开始读取然后进行后面的取值操作
    //还有一个移除操作
        virtual ~CachePolicy() = default;
        // 添加虚接口
        virtual void put(Key key, Value value) = 0;
        // key是传入的key，value是输出的value引用 | 读取成功返回true
        //避免不必要的复制开销，节约内存，同时支持某些可以复制但是不能拷贝的类型
        virtual bool get(Key key, Value& value) = 0;
        // 删除成功找到key并直接返回true
        virtual Value get(Key key) = 0;
        // 删除指定key的缓存
        virtual void remove(Key key) = 0;
    };

}

#endif // __CACHEPOLICY_HPP__
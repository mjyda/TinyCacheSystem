#ifndef __LFUCACHE_HPP__
#define __LFUCACHE_HPP__

#include<iostream>
#include<memory>
#include<unordered_map>
#include<mutex>
#include<climits>
#include"CachePolicy.hpp"

namespace myCache {
    template<class Key,class Value>
    class LFUCache;
    //某一频率的节点列表
    template<class Key, class Value>
    class FreqList {
        friend class LFUCache<Key, Value>;

    public:
        struct Node {
            int freq;//访问频率
            Key key;
            Value value;
            //不都用shared_ptr，防止循环引用，打破循环，防止内存泄漏
            //weak_prt是弱引用，不会增加引用计数，是一个观察者，要增加引用要用lock()函数，进行转换
            std::weak_ptr<Node> pre;
            std::shared_ptr<Node> next;
            //构造参数，空参构造和有参构造
            Node():freq(1),next(nullptr){}
            Node(Key key,Value value):freq(1),key(key),value(value),next(nullptr){}
        };

        typedef std::shared_ptr<Node> NodePtr;
        int _freq;//访问频率
        NodePtr _head;//哨兵头节点
        NodePtr _tail;//哨兵尾节点

    public:
        explicit FreqList(int freq)//explicit防止隐式转换
            :_freq(freq), _head(std::make_shared<Node>()), _tail(std::make_shared<Node>())
        {
            _head->next = _tail;
            _tail->pre = _head;
        }

        bool isEmpty()const {
            return _head->next == _tail;
        }
        /**************************************/
        //双向链表，node的pre和next，然后原本节点的，按照自己的理解进行写
        //node->pre=tail->pre;
        //node->next=tail;
        //tail->pre->next=node;
        // tail->pre=node;
        void addNode(NodePtr node) {
            if (!node || !_head || !_tail) return;
            //tail前插入节点，不是真正的尾部
            node->pre = _tail->pre;
            node->next = _tail;
            //实现双向的循环链表，原本tail的pre指向新加入的node，tail前的节点的next指向新加的node
            //因为pre是weak_ptr，所以需要lock一下，转换一下
            //lock()函数将weak_ptr转换为shared_ptr，以便访问其成员
            //如果存在则访问有效的shared_ptr，否则返回nullptr
            _tail->pre.lock()->next = node;
            _tail->pre = node;
        }
        /**************************************/
        //移除节点
        void removeNode(NodePtr node) {
            if (!node || !_head || !_tail) {
                return;
            }
            //判断节点前后的链接是不是有效果
            //expired()函数用于检查weak_ptr所指向的对象是否已经被销毁,若是被销毁了就是返回true
            if (node->pre.expired() || node->next == nullptr) {
                return;
            }
            //前驱节点采用了弱引用的形式，需要lock函数转换一下
            auto pre = node->pre.lock();
            //双向链表需要互相指向
            pre->next = node->next;
            node->next->pre = pre;
            node->next = nullptr;//需要确保置空，断开连接，因为智能指针会自动释放内存

        }
        //得到第一个节点的操作
        //const成员函数，表示不会修改类的成员变量，也就是不改变数据，只能进行读的操作
        //同时还有可以被const和非const对象调用，但是const对象只能调用const成员函数
        NodePtr getFirstNode()const {
            //哨兵节点，不存储实际的数据
            return _head->next;
        }

    };

    //定义缓存类模板，并且实现基类的接口
    template <class Key,class Value>
    class LFUCache :public CachePolicy<Key, Value>
    {
    public:
    //重命名的规则，方便后面使用，将前面的替换成了后面的数  
    /**************************************/
    //typename 在模板编程中是必须的，用于明确告诉编译器某个依赖名称是一个类型。
    //这个是上面实现的原本的FreqList类中的Node节点
        typedef typename FreqList<Key, Value>::Node Node;
        typedef std::shared_ptr<Node> NodePtr;
        typedef std::unordered_map<Key, NodePtr> NodeMap;
        /**************************************/
    private:
        //添加操作
        void putInternal(Key key, Value value) {
            if (_nodeMap.size() >= _capacity && _capacity > 0) { // 修改确保容量判断
                //缓存已经满了，删除不经常使用的节点，更新当前平均访问频率和可能的最大访问频率
                kickOut();
            }
            //如果缓存没满的话可以接着来添加节点
            NodePtr node = std::make_shared<Node>(key, value);
            _nodeMap[key] = node;
            //加到访问的频率列表中
            addToFreqList(node);
            //增加访问频率
            addFreqNum();
            //访问的频率初始化为1
            _minFreq = std::min(_minFreq, 1);//初始化node的freq为1
        }

        //获取操作
        void getInternal(NodePtr node, Value& value) {
            //找到之后需要移动到头部频率列表，并移除原节点，然后放到+1之后的频率列表中，这句话的解释需要看清原来_freqToFreqList的定义
           //  因为是每个频率分组的，所以需要先移除原来的频率列表，然后放到新的频率列表中
            value = node->value;
            removeFromFreqList(node);
            node->freq++;
            addToFreqList(node);
            //如果node的+1之后的freq之前没有访问频率节点，并且该之前的节点列表为空
            //那么需要将_minFreq更新为node的访问频率
            // 节点原来在最小频率层，原频率列表存在，原频率列表现在为空
            if (_minFreq == node->freq - 1 && _freqToFreqList.find(node->freq - 1) != _freqToFreqList.end() 
                && _freqToFreqList[node->freq - 1]->isEmpty()) {
                _minFreq++;//满足上面的条件，原频率就是不存在了，所以需要更新最小频率
            }
            addFreqNum();
        }

        //移除队列中的过期节点
        void kickOut() {
            //检查最小频率对应的列表是否存在,如果不存在直接返回（防御性编程）
            if (_freqToFreqList.find(_minFreq) == _freqToFreqList.end()) return;
            //存在之后，获取第一个节点
            NodePtr node = _freqToFreqList[_minFreq]->getFirstNode();
            //检查节点是否有效，避免操作已经损坏的节点
            if (!node || !node->next) return; // 增加安全性检查
            //记录减少的访问频率,方便后面的访问查找
            int decreaseNum = node->freq;
            //从节点映射中移除节点
            _nodeMap.erase(node->key);
            //从频率列表中移除节点
            removeFromFreqList(node);
            //减少平均访问频率
            decreaseFreqNum(decreaseNum);
        }

        //从频率列表中移除节点
        void removeFromFreqList(NodePtr node) {
            if (!node) return;
            //auto自动获取类型，比较方便，简化声明，避免复杂的类型推导，提高代码的简洁性
            auto freq = node->freq;
            if (_freqToFreqList.find(freq) != _freqToFreqList.end()) {
                _freqToFreqList[freq]->removeNode(node);
            }
        }
       //添加到频率列表
        void addToFreqList(NodePtr node) {
            if (!node) {
                return;
            }
            auto freq = node->freq;
            //添加之前判断是否存在该频率的列表
            //如果该频率的列表不存在的话，就需要新建一个频率列表
            //使用 std::make_shared 创建智能指针管理的 FreqList 对象
            if (_freqToFreqList.find(freq) == _freqToFreqList.end()) {
                _freqToFreqList[freq] = std::make_shared<FreqList<Key, Value>>(freq);
            }
            //加入数据，前提要明白这个_freqToFreqList的定义
            _freqToFreqList[freq]->addNode(node);
        }

        //增加平均访问频率
        void addFreqNum() {
            _curTotalNum++;
            if (_nodeMap.empty()) {
                _curAverageNum = 0;
            }
            else {
                _curAverageNum = _curTotalNum / _nodeMap.size();
            }
            // 缓存访问频率的监控和调控机制
            //如果当前平均访问频率超过最大平均访问频率，需要处理
            if (_curAverageNum > _maxAverageNum) {
                //处理超过最大平均访问频率的情况
                handleOverMaxAverageNum();
            }
        }

        //减少平均访问频率
        void decreaseFreqNum(int num) {
            _curTotalNum -= num;
            if (_nodeMap.empty()) {
                _curAverageNum = 0;
            }
            else {
                _curAverageNum = _curTotalNum / _nodeMap.size();
            }
        }

        //处理超过最大平均访问频率
        //处理平均访问频率过高的调控函数，通过降低所有节点的频率来重置缓存的热度分布
        void handleOverMaxAverageNum() {
            if (_nodeMap.empty()) return;
            int cnt = 0;
            //处理每个节点的
            for (auto it = _nodeMap.begin(); it != _nodeMap.end();) {
                //判断节点是否有效
                if (!it->second) {
                    it = _nodeMap.erase(it);
                    continue;
                }
                ++cnt;
                NodePtr node = it->second;
                //拿出来进行操作后，重新的加入进行
                removeFromFreqList(node);
                node->freq -= _maxAverageNum / 2;
                //处理不满足为1的情况
                if (node->freq < 1) {
                    node->freq = 1;
                }
                addToFreqList(node);
                ++it;
            }
            //处理总的计数的操作的
            _curTotalNum -= (_maxAverageNum / 2) * cnt;
            //计算平均访问频率
            if (cnt > 0) {
                _curAverageNum = _curTotalNum / cnt;
            }
            //因为前面处理频率导致之后的发生改变了，所以需要处理逻辑，进行更新
            updateMinFreq();
        }

       //更新最小访问频率
        void updateMinFreq() {
            _minFreq = INT_MAX;
            //这个循环的目的是找到当前缓存中所有非空频率列表中的最小频率值。
            for (const auto& freqList : _freqToFreqList) {
                //检查频率列表是否非空，检查智能指针是否有效且列表不为空
                if (freqList.second && !freqList.second->isEmpty()) {
                    _minFreq = std::min(_minFreq, freqList.first);
                }
            }
            if (_minFreq == INT_MAX) {
                _minFreq = 1;
            }
        }
    public:
        LFUCache(int capacity,int maxAverageNum=10):
            _capacity(capacity),
            _minFreq(1), // 初始化为1而不是INT_MAX
            _maxAverageNum(maxAverageNum),
            _curAverageNum(0),
            _curTotalNum(0)
        {}
        //重写基类的析构函数，default表示使用编译器生成的默认实现
        ~LFUCache()override = default;

        void put(Key key, Value value) override {
            if (_capacity == 0) {
                return;
            }
            //确保线程安全，RALL风格，互斥锁
            //std::lock_guard 是 C++ 标准库中的一个模板类，用于简化互斥锁（mutex）的使用，确保在作用域结束时自动释放锁，从而防止死锁和资源泄漏。
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            //这个是nodeMAp而不是_freqToFreqList
            if (it != _nodeMap.end()) {
                it->second->value = value;
                getInternal(it->second, value);
                return;
            }
            putInternal(key, value);
        }

        bool get(Key key, Value& value)override {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if (it != _nodeMap.end()) {
                getInternal(it->second, value);
                return true;
            }
            return false;
        }

        Value get(Key key)override {
            Value value{};  // 修改确保初始化
            // 调用bool get(Key, Value&)版本
            //如果key存在，value 会被修改为实际值
            //如果key不存在，value 保持默认值
            get(key, value);
            return value;
        }

        //清空栈，释放资源
        void purge() {
            // 线程1：执行purge()
            // purge();
            // 线程2：同时执行put()
            // put(key, value);
            //线程1清空了_nodeMap
           // 线程2同时向已清空的_nodeMap添加数据
           // 可能导致数据丢失或损坏
            std::lock_guard<std::mutex> lock(_mutex);
            _nodeMap.clear();
            _freqToFreqList.clear();
        }
        
        // 提供给内部测试的公共方法
        //size_t表示节点的数量
        size_t size() const {
            std::lock_guard<std::mutex> lock(_mutex);
            return _nodeMap.size();
        }
        
        bool exists(const Key& key) const {
            std::lock_guard<std::mutex> lock(_mutex);
            return _nodeMap.find(key) != _nodeMap.end();
        }
        
        void remove(Key key) override {
            std::lock_guard<std::mutex> lock(_mutex);
            auto it = _nodeMap.find(key);
            if (it != _nodeMap.end()) {
                removeFromFreqList(it->second);
                _nodeMap.erase(it);
            }
        }

    private:
        int _capacity;//缓存容量
        int _minFreq;//最小访问频率，即具有最少访问频率的节点数量
        int _maxAverageNum;//最大平均访问次数
        int _curAverageNum;//当前的平均访问次数
        int _curTotalNum;//当前总访问次数
        std::mutex _mutex;//互斥锁
        NodeMap _nodeMap;//key-node *映射
        std::unordered_map <int, std::shared_ptr<FreqList<Key, Value>> > _freqToFreqList;
    };

}

#endif // __LFUCACHE_HPP__
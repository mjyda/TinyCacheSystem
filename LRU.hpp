 #ifndef __LRU_HPP__
#define __LRU_HPP__

#include<iostream>
#include<memory>
#include<unordered_map>
#include<mutex>
#include"CachePolicy.hpp"

namespace myCache{
	//前向声明
	template<class Key,class Value>
	class LRUCache;

	template<class Key,class Value>
	class LRUNode{
		typedef LRUNode<Key,Value> Node;
		friend class LRUCache<Key, Value>;
	private:
		Key _key;
		Value _value;
		std::weak_ptr<Node> _prev;//weak_ptr防止循环引用，在前面的LFU中已经有详细的补充
		std::shared_ptr<Node> _next;
	public:
		LRUNode(Key key,Value value):_key(key),_value(value){}

		//获取key
		Key getKey() const {
			return _key;
		}
		//获取value
	       Value getValue() const{
			return _value;
		}
		//设置value
		void setValue(Value value){
			_value = value;
		}
	};

	template<class Key,class Value>
	class LRUCache:public myCache::CachePolicy<Key,Value>{
		typedef LRUNode<Key,Value> Node;
		typedef std::shared_ptr<Node> NodePtr;
		typedef std::unordered_map<Key,NodePtr> NodeMap;
	
	private:
		//更新已存在的节点
		void updateExistingNode(NodePtr node, const Value& value){
			node->setValue(value);
			moveToMostRecent(node);
		}
		//添加新节点
		void addNewNode(const Key& key, const Value& value){
			if (_nodeMap.size() >= _capacity) {
				//如果缓存已满，删除最久未使用的节点
				evictLeastRecent();
			}
			NodePtr newNode = std::make_shared<Node>(key, value);
			_nodeMap[key]=newNode;
			insertNode(newNode);
		}
		//移动节点到最常使用位置
		void moveToMostRecent(NodePtr node){
			removeNode(node);
			insertNode(node);
		}
		
		//断开节点与前后节点的连接
		void removeNode(NodePtr node) {
			if (!node->_prev.expired() && node->_next) {
				auto prev = node->_prev.lock();
		              prev->_next = node->_next;
		              node->_next->_prev = prev;
				node->_next = nullptr;
				node->_prev.reset();
			}
		}
		//驱逐最久未使用的节点
		void evictLeastRecent() {
			NodePtr node = _head->_next;
			if (node != _tail) {
				removeNode(node);
				_nodeMap.erase(node->getKey());
			}
		}
		//插入节点到尾部（最常使用位置）
		void insertNode(NodePtr node) {
			node->_next = _tail;
			node->_prev = _tail->_prev;
			_tail->_prev.lock()->_next = node;
			_tail->_prev = node;
		}

	public:
		LRUCache(int capacity):_capacity(capacity),
			_nodeMap(),
			_mutex(){
		 _head = std::make_shared<Node>(Key(),Value());
		 _tail = std::make_shared<Node>(Key(),Value());
		 _head->_next=_tail;
		 _tail->_prev=_head;
	 }
	 ~LRUCache() override=default;

	 //添加接口
	 void put(Key key, Value value) override {
	  if (_capacity <= 0) return;
	  std::lock_guard<std::mutex> lock(_mutex);
	  auto it=_nodeMap.find(key);
	  if (it != _nodeMap.end()) {
	 	 //如果当前节点存在，更新数据并移动到最常使用位置
		 //指向的是那个节点，更新值
	    updateExistingNode(it->second, value);
	 	 return;
	  }
	        addNewNode(key, value);
	 }

	 //key是传入的key，value是返回的value，通过引用传递| 成功返回true否则返回false
	bool get(Key key, Value& value) override {
	  std::lock_guard<std::mutex> lock(_mutex);
	  auto it=_nodeMap.find(key);
	  if (it != _nodeMap.end()) {
	 	 moveToMostRecent(it->second);
	     value = it->second->getValue();
	 	 return true;
	  }
	  value = Value{}; // 确保未找到时也返回默认值
	  return false;
	 }

	 //重载get方法，直接返回value
	Value get(Key key) override {
	  Value value{};
	  get(key, value);
	  return value;
	 }
	 
	 //删除
	 void remove(Key key) override {
	  std::lock_guard<std::mutex> lock(_mutex);
	  auto it=_nodeMap.find(key);
	  if (it != _nodeMap.end()) {
	 	 removeNode(it->second);
	 	 _nodeMap.erase(it);
	  }
	 }

private:
	 int _capacity;
	 NodeMap _nodeMap;
	 std::mutex _mutex;
	 NodePtr _head;
	 NodePtr _tail;
	};
}

#endif // !__LRU_HPP__
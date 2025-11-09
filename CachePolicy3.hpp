 #ifndef  __CACHEPOLICY_HPP__
#define  __CACHEPOLICY_HPP__

#include<iostream>
#include<memory>
#include<mutex>
#include<unordered_map>

namespace Cache { 

	template<class Key,class Value>
	class CachePolicy { 
	public:
		virtual ~CachePolicy() {};
		//添加缓存接口
		virtual void put(Key key, Value value) = 0;
		//key是传入参数，访问到的值以传出参数的形式返回 |访问成功，返回true
		virtual bool get(Key key, Value& value) = 0;
		//如果缓存中能找到key，则返回true
		virtual Value get(Key key) = 0;
		//删除指定key的缓存项
		virtual void remove(Key key) = 0;
	};

}

#endif // ! __CACHEPOLICY_HPP__
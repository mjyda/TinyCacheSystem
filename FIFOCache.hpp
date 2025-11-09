#include<iostream>
#include<queue>
#include<unordered_set>
#include<vector>

class FIFOCache {

public:
	////构造函数，初始化缓存容量
	FIFOCache(int cap):capacity(cap){}

	//访问页面，如果发生缺页错误返回true，表示缺页

	bool accessPage(int pageNum) {
		
		if (pageSet.find(pageNum) != pageSet.end()) {
			return false;
		}
		//缺页情况下，页面不在缓存中
		//如果缓存已经满了，需要移除最早进入的页面
		if (pageQueue.size() == capacity) {
			int oldestPage = pageQueue.front();
			pageQueue.pop();
			pageSet.erase(oldestPage);
		}

		//将新页面加入缓存
		pageQueue.push(pageNum);
		pageSet.insert(pageNum);
		return true;
	}
	//显示当前缓存页面
	void displayCache() {
		std::cout << "  当前缓存中的数据： ";

		//由于queue不支持直接的遍历，所以需要临时队列
		//不能用queue直接的访问，因为存在会弹出数据，但是我们不希望这样做，所以进行一个拷贝的暂时队列，然后进行遍历
		std::queue<int> tempQueue = pageQueue;

		while (!tempQueue.empty()) {
			std::cout << tempQueue.front() << " ";
			tempQueue.pop();
		}
		std::cout << std::endl;
	}
	//获取当前缓存大小
	int getCurrnetSize() {
		return pageQueue.size();
	}
	//获取缓存容量
	int getCapacity() {
		return capacity;
	}

private:
	int capacity;//缓存容量
	std::queue<int> pageQueue;//管理页面进入顺序的队列
	std::unordered_set<int> pageSet;//用于快速判断页面是否存在的集合
};

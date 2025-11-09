#include<iostream>
 
#include"FIFOCache.hpp"

int main() {

	 //当将容量从三到四的时候就可以看到belady现象的出现
	 //从原来的75%（3）到现在的83.3%，页框增大反而缺页率上升
    
	//创建容量为3的FIFO缓存
	FIFOCache cache(4);

	//页面访问序列
	std::vector<int> pageAccesses = { 1, 2, 3, 4, 1, 2, 5, 1, 2, 3, 4, 5 };
	int pageFaults = 0;

	std::cout << "FIFO页面置换算法演示，内存分配3个页框" << std::endl;
	std::cout << "页面访问序列：";
	for (int page : pageAccesses) {
		std::cout << page << " ";
	}

	std::cout << std::endl;
	//模拟页面的访问
	for (int i = 0; i < pageAccesses.size(); ++i) {
		//普通的遍历操作，复制，然后调用函数的方法
		int page = pageAccesses[i];
		bool isPageFault = cache.accessPage(page);
		
		if (isPageFault) {
			pageFaults++;
			std::cout << "访问页面 " << page << "->缺页异常";
		}
		else {
			std::cout << "访问页面 " << page << " -> 命中";
		}
		cache.displayCache();
	}
	std::cout << std::endl<< "缺页次数：" << pageFaults << std::endl;
	//计算并显示缺页率
	std::cout << "缺页率：" << (double)pageFaults / pageAccesses.size() * 100 << "%" << std::endl;

	return 0;
}
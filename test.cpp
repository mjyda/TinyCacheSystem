#include"../LRU.hpp"
#include"../LRUK.hpp"
#include"../HashLRU3.hpp"
#include"../HashLFUCache.hpp"
#include"../FIFOCache.hpp"
#include"../ARCache.hpp"
#include<random>
#include<array>
using namespace myCache;

void printResults(const std::string& testName, int capacity, const std::vector<int>& get_operations, const std::vector<int>& hits) {
	std::cout << "=== " << testName << " ===" << std::endl;
	std::cout << "缓存容量：" << capacity << std::endl;
	std::cout << "LRU- 命中率： " << ((double)hits[0]) / get_operations[0] * 100 << "% " << " (" << hits[0] << "/" << get_operations[0] << ")" << std::endl;
	std::cout << "LFU- 命中率：" << ((double)hits[1] / get_operations[1]) * 100 << "%" << " (" << hits[1] << "/" << get_operations[1] << ")" << std::endl;
	std::cout << "ARC- 命中率：" << ((double)hits[2] / get_operations[2]) * 100 << "%" << " (" << hits[2] << "/" << get_operations[2] << ")" << std::endl;
}


void testHotDataAcess() {
	std::cout << "测试：最热数据访问" << std::endl;
	const int capacity = 20;
	const int OPERATION_NUM = 10000000;
	const int HOT_KEYS = 20;
	const int COLD_KEYS = 5000;
	//创建最热和最冷的数据，模拟真实场景
	myCache::LRUCache<int, std::string> lru(capacity);
	myCache::LFUCache<int, std::string> lfu(capacity, 10);
	myCache::ArcCache<int, std::string> arc(capacity);
	//创建随机数生成器，避免使用rand() 因为它是伪随机
	std::random_device rd;
	std::mt19937 gen(rd());

	//创建指针数组，指向各个缓存实例（多态）
	std::array<CachePolicy<int, std::string>*, 3> caches = { &lru,&lfu,&arc };
	std::vector<int> hits(3, 0); //记录各算法缓存命中次数
	std::vector<int> get_operatrions(3, 0);//记录各算法测试get操作总次数
	std::vector<std::string> names = { "LRU","LFU","ARC" };

		//为了公平竞争，每个算法使用相同的操作序列进行测试
	for (int i = 0; i < caches.size(); i++) {

		//预热缓存，放入一些初始数据
		for (int key = 0; key < HOT_KEYS; ++key) {
			std::string value = "value" + std::to_string(key);
			caches[i]->put(key, value);
		}
		//交替执行put和get操作，模拟实际的混合数据访问模式
		for (int op = 0; op < OPERATION_NUM; ++op) {
			//根据系统特征决定读写操作频率
			//30%概率执行写操作
			bool isPut = (gen() % 100 < 30);
			int key;
			//70% 访问最热的数据，30%访问冷数据
			if (gen() % 100 < 70) {
				key = gen() % HOT_KEYS;//热点数据
			}
			else {
				key = HOT_KEYS + (gen() % COLD_KEYS);
			}
			if (isPut) {
				//执行put操作
				std::string value = "value" + std::to_string(key) + "_v" + std::to_string(op % 100);
				caches[i]->put(key, value);
			}
			else {
				//执行get操作
				std::string result;
				get_operatrions[i]++;
				if (caches[i]->get(key, result)) {
					hits[i]++;
				}
			}
		}

	}
	printResults("最热数据访问测试", capacity, get_operatrions, hits);
}

void testLoopPattern() {
	std::cout << "\n=== 测试场景2：循环扫描访问 ===" << std::endl;

	const int capacity = 20;
	const int LOOP_SIZE = 5000;
	const int OPERATION_NUM = 10000000;
	//创建循环扫描范围，小于总容量避免全部缓存
	myCache::LRUCache<int, std::string> lru(capacity);
	myCache::LFUCache<int, std::string> lfu(capacity, 10);
	myCache::ArcCache<int, std::string> arc(capacity / 2);

	std::array<CachePolicy<int, std::string>*, 3> caches = { &lru,&lfu,&arc };
	//分别为什么思路
	std::vector<int> hits(3, 0);
	std::vector<int> get_operatrions(3, 0);
	std::vector<std::string> names = { "LRU","LFU","ARC" };

		//创建随机数生成器
	std::random_device rd;
	std::mt19937 gen(rd());
	//为了公平竞争，每个算法使用相同的操作序列进行测试
	for (int i = 0; i < caches.size(); i++) {
		//预热缓存，放入一些初始数据
		for (int key = 0; key < LOOP_SIZE / 5; ++key) {
			std::string value = "value " + std::to_string(key);
			caches[i]->put(key, value);
		}
		//跟踪循环扫描当前位置
		int current_pos = 0;
		//交替执行put和get操作，模拟实际的混合数据访问模式
		for (int op = 0; op < OPERATION_NUM; ++op) {
			//20%概率执行put操作，80%概率执行get操作
			bool isPut = (gen() % 100 < 20);
			int key;

			//根据不同模式进行扫描
			if (op % 100 < 60) {
				//60%顺序扫描
				key = current_pos;
				current_pos = (current_pos + 1) % LOOP_SIZE;
			}
			else {
				//10%随机访问
				key = LOOP_SIZE + (gen() % (OPERATION_NUM));
			}
			if (isPut) {
				std::string value = "loop " + std::to_string(key) + "_v" + std::to_string(op % 100);
				caches[i]->put(key, value);
			}
			else {
				//执行get操作
				std::string result;
				get_operatrions[i]++;
				if (caches[i]->get(key, result)) {
					hits[i]++;
				}
			}

		}
	}
	printResults("循环扫描访问", capacity, get_operatrions, hits);
}

void testWorkloadShift() {
	std::cout << "\n=== 测试场景3：工作负载热点变化测试 ===" << std::endl;
	const int CAPACITY = 20;
	const int OPERATION_NUM = 10000000;
	const int PHASE_LENGTH = OPERATION_NUM / 5;
	//创建缓存实例，每个阶段测试不同长度
	myCache::LRUCache<int, std::string> lru(CAPACITY);
	myCache::LFUCache<int, std::string> lfu(CAPACITY, 10);
	myCache::ArcCache<int, std::string> arc(CAPACITY / 2);

	//创建随机数生成器
	std::random_device rd;
	std::mt19937 gen(rd());
	//创建缓存指针数组
	std::array<CachePolicy<int, std::string>*, 3> caches = { &lru, &lfu, &arc };
	std::vector<int> hits(3, 0);
	std::vector<int> get_operations(3, 0);
	std::vector<std::string> names = { "LRU", "LFU", "ARC" };

	//为每种缓存算法使用相同的操作序列进行测试
	for (int i = 0; i < caches.size(); ++i) {
		//预热缓存，放入一些初始数据
		for (int key = 0; key < 5; ++key) {
			std::string value = "init " + std::to_string(key);
			caches[i]->put(key, value);
		}
		//分阶段测试，每个阶段有不同的访问模式
		for (int op = 0; op < OPERATION_NUM; ++op) {
			//确定当前阶段
			int phase = op / PHASE_LENGTH;
			//每个阶段读写操作不同 --优化访问模式
			int putProbability;
			switch (phase) {
			case 0:
				putProbability = 15;
				break;// 阶段1: 热点数据，15%写操作率
			case 1:
				putProbability = 30;
				break; // 阶段2: 范围扩大，写操作率为30%
			case 2:
				putProbability = 10;
				break;// 阶段3: 顺序扫描，10%写保持稳定
			case 3:
				putProbability = 25;
				break;// 阶段4: 局部访问微升为25%
			case 4:
				putProbability = 20;
				break;// 阶段5: 混合访问，写操作率为20%
			default:
				putProbability = 20;
			}
			//确定是否执行写
			bool isPut = (gen() % 100 < putProbability);

			//根据不同阶段选择不同的访问模式，选择key--优化访问范围
			int key;
			if (op < PHASE_LENGTH) {
				// 阶段1: 热点数据 - 热点数据10个5个使用热点数据
				key = gen() % 10;
			}
			else if (op < 2 * PHASE_LENGTH) {
				// 阶段2: 范围扩大 - 小范围从1000到400使用范围扩大
				key = gen() % 400;
			}
			else if (op < 3 * PHASE_LENGTH) {
				//阶段3: 顺序扫描，循环100个键
				key = (op - PHASE_LENGTH * 2) % 100;
			}
			else if (op < PHASE_LENGTH * 4) {
				//阶段4: 局部访问 -优化局部访问范围小
				//模拟局部访问，每个局部范围大小为15，接近缓存大小20
				int locality = (op / 800) % 5;// 局部性为5个局部区域
				key=locality * 15 + (gen() % 15);// 每个区域15个键
			}
			else {
				//阶段5: 混合访问 --模拟热点数据时序
				int r=gen() % 100;
				if (r < 40) {
					// 40%访问热点数据（其中30%递增），
					key=gen() % 5;
				}
				else if (r < 70) {
					// 30%访问中等范围
					key = 5 + (gen() % 45);//中等范围大小为50个键
				}
				else {
					// 30%访问大范围数据减少40%，
					key = 50 + (gen() % 350);//大范围也应该减小
				}
				
			}
			if (isPut) {
                std::string value = "value  " + std::to_string(key) + "_p" + std::to_string(phase);
				caches[i]->put(key, value);
			}
			else {
				//执行get操作并统计命中率
				std::string result;
                get_operations[i]++;
                if (caches[i]->get(key, result)) {
					hits[i]++;
				}
			}
		}

	}

	printResults("工作负载热点变化测试", CAPACITY, get_operations, hits);
}




int main() {
	testHotDataAcess();
	testLoopPattern();
	testWorkloadShift();

	return 0;

}
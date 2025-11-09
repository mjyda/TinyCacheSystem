#include"HashLFUCache.hpp"
using namespace myCache;
using namespace std;


HashLFUCache<int, int> hashlfu(1000, 10, 50);

//多线程缓存访问测试函数
//但是这个需要自己去针对写一份测试的数据
void threadFunc() {
    for (int i = 0; i < 20; i++) {
        hashlfu.put(i, i);
        hashlfu.get(i);
    }
}

void test(int n) {
    for (int i = 1; i <= 5; i++) {
        hashlfu.put(1, 1);
        hashlfu.put(2, 2);
        hashlfu.put(3, 3);
    }
    hashlfu.put(4, 4);
    for (int i = 1; i <= 10; i++) {
        int val;
        if (hashlfu.get(i, val)) {
            cout << "thread: " << n << " true key=" << i << "  value=" << val << endl;
        }
        else {
            cout << "thread: " << n << " false key=" << i << endl;
        }
    }
}

int main() {
   test(0);
   return 0;
}
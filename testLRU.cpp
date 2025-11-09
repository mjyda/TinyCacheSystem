 #include"LRU.hpp"
#include<iostream>
using namespace std;

#include<iostream>
using namespace std;
using namespace myCache;

int main() {
    LRUCache<int, int> lruCache(3);

    // 添加3个元素，填满缓存
    cout << "Step 1: 添加元素 1, 2, 3" << endl;
    lruCache.put(1, 1);
    lruCache.put(2, 2);
    lruCache.put(3, 3);

    // 访问元素1，使其为最近使用
    cout << "Step 2: 访问元素 1" << endl;
    int value;
    lruCache.get(1, value);

    // 添加元素4，应该驱逐元素2，因为它是最久未使用的
    cout << "Step 3: 添加元素 4，应该驱逐元素 2" << endl;
    lruCache.put(4, 4);

    // 检查元素是否存在
    cout << "Step 4: 检查元素是否存在" << endl;
    for (int i : {1, 2, 3, 4}) {
        int value;
        if (lruCache.get(i, value)) {
            cout << "get " << i << " success, value: " << value << endl;
        }
        else {
            cout << "get " << i << " failed" << endl;
        }
    }

    return 0;
}
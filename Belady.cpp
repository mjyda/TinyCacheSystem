#include<iostream>
#include<queue>
#include<unordered_set>
#include<vector>
#include<unordered_map>
#include<random>
using namespace std;

void print_frame(vector<int>& frame_pages) {
	for (auto& page : frame_pages) {
		cout << page << " ";
	}
}

int belady(vector<int>& token, int frameNUm) {

	cout << "最优置换算法的页面访问顺序->";
	print_frame(token);
	cout << "\n内存为进程分配的页框数量=" << frameNUm << endl;
	int n = token.size();
	//缺页次数
	int page_missing_count = 0;

	int l = 0,r = 0;
	//内存中的页面
	vector<int> pages_array;
	//维护一个大小为frameNum的哈希表
	unordered_map<int, int> pages_map;
	while (r < n) {
		cout << "内存中的页面为=";
		print_frame(pages_array);
		int last = token[r];
		cout << "当前要访问的页面为=" << last << "\n";
		if (pages_map[last] > 0) {
			cout << "因为页面" << last << " 在页框中的位置为" << pages_map[last] << "所以不需要缺页\n";
			r++;
			continue;
		}
		cout << "因为页面" << last << " 不在页框中，所以需要缺页:( \n\n";
		cout << "缺页异常累计=" << ++page_missing_count << endl;
		cout << "需要将页面加入内存=>\n";
		if (r - l + 1 > frameNUm) {
			cout << "因为内存已满，需要淘汰最远的页面，淘汰页面";
			pages_map[pages_array[0]]--;
			pages_array.erase(pages_array.begin(), pages_array.begin() + 1);
			pages_array.push_back(last);
			print_frame(pages_array);
			pages_map[last]++;
			l++;
		}
		else {
			cout << "因为内存未满，直接加入页面=\n";
			pages_array.push_back(last);
			cout << "加入页面后，内存中的页面为=\n";
			print_frame(pages_array);
			pages_map[last]++;
		}
		r++;
	}
	return page_missing_count;
}

/************************************************************/
//生成指定范围内的随机数，范围[minVal,maxVal]

int randomNumberInRange(int minVal, int maxVal) {
	random_device cd;//用于获取随机数
	mt19937 gen(cd());//使用梅森旋转算法生成随机数
	uniform_int_distribution<> dis(minVal, maxVal);//产生均匀分布指定范围的随机数

	return dis(gen);
}
/************************************************************/

vector<int> result;

vector<int>& generateRandomVector(int minSize, int maxSize, int minVal, int maxVal) {
	int size = randomNumberInRange(minSize, maxSize);//随机确定向量大小
	
	result.reserve(size);//预先分配空间，提高效率
	for (int i = 0; i < size; ++i) {

		result.push_back(randomNumberInRange(minVal, maxVal));

	}
	return result;


}

int main() {

	string s = string(60, '=');
	cout << s;
	int a = belady(generateRandomVector(10, 15, 0, 3), 3);

	cout << s;
	cout << "页框为3缺页累计=" << a << endl
		<< "\n\n\n\n";
	int b = belady(generateRandomVector(10, 15, 0, 3), 4);

	cout << s;
	cout << "页框为4缺页累计=" << b << endl
		<< "\n\n\n\n\n";
	int c = belady(generateRandomVector(10, 10, 0, 3), 3);
	cout << s;
	cout << "页面为3缺页累计=" << c << endl
		<< "\n\n\n\n";
	int d = belady(generateRandomVector(10, 10, 0, 3), 4);
	cout << s;
	cout << "页框为4缺页累计=" << d << endl
		<< "\n\n\n\n";
	cout << "四种情况下的缺页异常次数分别为=>\n"
		<< a << "\n"
		<< b << "\n"
		<< c << "\n"
		<< d << "\n\n";
	return 0;
}
#include "PoolAllocator.hpp"
#include "MyList.hpp"

#include <functional>
#include <iostream>
#include <map>
#include <utility>

long long factorial(int n) {
    long long result = 1;
    for (int i = 2; i <= n; ++i) {
        result *= i;
    }
    return result;
}

template <class Map>
void print_map(const Map& m) {
    for (const auto& kv : m) {
        std::cout << kv.first << ' ' << kv.second << '\n';
    }
}

int main() {
    std::cout << "std::map with std::allocator\n";
    std::map<int, int> map1;

    for (int i = 0; i < 10; ++i) {
        map1[i] = factorial(i);
    }
    print_map(map1);

    using MapValue = std::pair<const int, int>;
    using MapAlloc = PoolAllocator<MapValue, 10>;

    std::cout << "std::map with PoolAllocator, batch = 10\n";

    MapAlloc mapAlloc;

    {
        std::map<int, int, std::less<int>, MapAlloc> map2(mapAlloc);
        for (int i = 0; i < 10; ++i) {
            map2[i] = factorial(i);
        }
        print_map(map2);
    }

    // Полное освобождение памяти
    mapAlloc.release();

    std::cout << "MyList with std::allocator\n";
    MyList<int> list1;
    for (int i = 0; i < 10; ++i) {
        list1.push_back(i);
    }
    std::cout << "list1: ";
    for (int value : list1) {
        std::cout << value << ' ';
    }
    std::cout << "\nsize = " << list1.size()
              << ", empty = " << list1.empty() << '\n';

    using ListAlloc = PoolAllocator<int, 10>;
    ListAlloc listAlloc;

    std::cout << "MyList with PoolAllocator \n";
    {
        MyList<int, ListAlloc> list2(listAlloc);
        for (int i = 0; i < 10; ++i) {
            list2.push_back(i);
        }
        std::cout << "list2: ";
        for (int value : list2) {
            std::cout << value << ' ';
        }
        std::cout << "\nsize = " << list2.size()
                  << ", empty = " << list2.empty() << '\n';
    }

    listAlloc.release();

    return 0;
}
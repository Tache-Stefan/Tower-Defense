#include "core/Vector.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <utility>

namespace {

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

void test_default_state() {
    my_std::Vector<int> v;
    assert(v.empty());
    assert(v.size() == 0);
    assert(v.capacity() == 0);
    assert(v.data() == nullptr);
    assert(v.begin() == v.end());
}

void test_push_pop_and_access() {
    my_std::Vector<int> v;

    v.pop_back();
    assert(v.empty());

    // Push past initial capacity (10) to trigger reallocation
    for (int i = 0; i < 25; ++i) {
        v.push_back(i * 10);
    }

    assert(!v.empty());
    assert(v.size() == 25);
    assert(v.capacity() >= 25);
    assert(v.front() == 0);
    assert(v.back() == 240);
    assert(v.data() != nullptr);

    for (size_t i = 0; i < v.size(); ++i) {
        assert(v[i] == static_cast<int>(i * 10));
    }

    v.pop_back();
    assert(v.size() == 24);
    assert(v.back() == 230);

    v.clear();
    assert(v.empty());
    assert(v.size() == 0);
    assert(v.capacity() >= 25);
}

void test_reserve_and_resize() {
    my_std::Vector<uint32_t> v;
    v.reserve(16);
    assert(v.capacity() == 16);
    assert(v.size() == 0);

    v.reserve(8);
    assert(v.capacity() == 16);

    v.resize(10, 0xFFFFFFFFu);
    assert(v.size() == 10);
    for (size_t i = 0; i < v.size(); ++i) {
        assert(v[i] == 0xFFFFFFFFu);
    }

    // Resize further up beyond current capacity
    v[3] = 42u;
    v.resize(32, 7u);
    assert(v.size() == 32);
    assert(v.capacity() >= 32);
    assert(v[3] == 42u);
    assert(v[9] == 0xFFFFFFFFu);
    assert(v[10] == 7u);
    assert(v[31] == 7u);

    // Resize down
    v.resize(4);
    assert(v.size() == 4);
    assert(v[3] == 42u);
}

void test_iterators_and_structs() {
    my_std::Vector<Point> pts;
    pts.push_back({1.0f, 2.0f});
    pts.push_back({3.0f, 4.0f});
    pts.push_back({5.0f, 6.0f});

    float sum_x = 0.0f;
    for (const Point& p : pts) {
        sum_x += p.x;
    }
    assert(sum_x == 9.0f);

    const my_std::Vector<Point>& cpts = pts;
    assert(cpts.cbegin() + 3 == cpts.cend());
    assert(cpts.data()[1].y == 4.0f);
}

void test_copy_and_move() {
    my_std::Vector<int> a;
    for (int i = 1; i <= 5; ++i) {
        a.push_back(i);
    }

    // Copy constructor
    my_std::Vector<int> b(a);
    assert(b.size() == 5);
    b[0] = 999;
    assert(a[0] == 1); // Deep copy

    // Copy assignment
    my_std::Vector<int> c;
    c.push_back(100);
    c = a;
    assert(c.size() == 5);
    assert(c[4] == 5);
    c[1] = 888;
    assert(a[1] == 2);

    // Copy empty vector
    my_std::Vector<int> empty_vec;
    my_std::Vector<int> empty_copy(empty_vec);
    assert(empty_copy.empty());
    assert(empty_copy.data() == nullptr);

    // Move constructor
    my_std::Vector<int> d(std::move(a));
    assert(d.size() == 5);
    assert(d[0] == 1);
    assert(a.empty());
    assert(a.capacity() == 0);
    assert(a.data() == nullptr);

    // Move assignment
    my_std::Vector<int> e;
    e = std::move(d);
    assert(e.size() == 5);
    assert(e[4] == 5);
    assert(d.empty());
    assert(d.data() == nullptr);
}

}

int main() {
    test_default_state();
    test_push_pop_and_access();
    test_reserve_and_resize();
    test_iterators_and_structs();
    test_copy_and_move();

    std::cout << "All Vector tests passed!\n";
    return 0;
}

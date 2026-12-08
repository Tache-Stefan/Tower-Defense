#include "core/SparseSet.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <utility>

namespace {

struct Position {
    float x = 0.0f;
    float y = 0.0f;
};

struct Health {
    int hp = 100;
    int max_hp = 100;
};

struct SlowEffect {
    float factor = 0.5f;
    float duration = 2.0f;
};

void test_default_state() {
    my_std::SparseSet<int> set;
    assert(set.empty());
    assert(set.size() == 0);
    assert(set.capacity() == 0);
    assert(set.data() == nullptr);
    assert(set.begin() == set.end());
    assert(!set.contains(0));
    assert(!set.contains(42));
    assert(!set.contains(my_std::SparseSet<int>::INVALID_INDEX));
    assert(set.try_get(0) == nullptr);
    assert(set.index_of(0) == my_std::SparseSet<int>::INVALID_INDEX);
}

void test_insert_lookup_and_overwrite() {
    my_std::SparseSet<Position> positions;

    Position& p5 = positions.insert(5, {10.0f, 20.0f});
    assert(p5.x == 10.0f && p5.y == 20.0f);

    positions.insert(0, {1.0f, 2.0f});
    positions.insert(42, {42.0f, 84.0f});
    positions.insert(100);

    assert(!positions.empty());
    assert(positions.size() == 4);
    assert(positions.contains(0));
    assert(positions.contains(5));
    assert(positions.contains(42));
    assert(positions.contains(100));
    assert(!positions.contains(1));
    assert(!positions.contains(99));
    assert(!positions.contains(101));

    assert(positions.get(5).x == 10.0f);
    assert(positions.get(42).y == 84.0f);
    assert(positions[100].x == 0.0f && positions[100].y == 0.0f);

    Position* ptr = positions.try_get(100);
    assert(ptr != nullptr);
    ptr->x = 7.5f;
    assert(positions.get(100).x == 7.5f);
    assert(positions.try_get(999) == nullptr);

    // Const lookup
    const my_std::SparseSet<Position>& cpos = positions;
    assert(cpos.get(0).x == 1.0f);
    assert(cpos[5].y == 20.0f);
    assert(cpos.try_get(42) != nullptr && cpos.try_get(42)->x == 42.0f);
    assert(cpos.try_get(77) == nullptr);

    // Overwrite existing entity
    positions.insert(5, {99.0f, 100.0f});
    assert(positions.size() == 4);
    assert(positions.get(5).x == 99.0f && positions.get(5).y == 100.0f);
}

void test_remove_swap_and_pop() {
    my_std::SparseSet<int> set;

    set.remove(0);
    set.remove(999);
    assert(set.empty());

    set.insert(10, 100);
    set.insert(20, 200);
    set.insert(30, 300);
    set.insert(40, 400);
    assert(set.size() == 4);

    set.remove(15);
    assert(set.size() == 4);

    // Remove middle element (20): last element (40) should swap into its dense slot
    const uint32_t old_idx_20 = set.index_of(20);
    set.remove(20);
    assert(set.size() == 3);
    assert(!set.contains(20));
    assert(set.try_get(20) == nullptr);
    assert(set.index_of(20) == my_std::SparseSet<int>::INVALID_INDEX);

    assert(set.contains(40));
    assert(set.index_of(40) == old_idx_20);
    assert(set.entity_at(old_idx_20) == 40);
    assert(set.component_at(old_idx_20) == 400);
    assert(set.get(40) == 400);
    assert(set.get(10) == 100);
    assert(set.get(30) == 300);

    set.remove(30);
    assert(set.size() == 2);
    assert(!set.contains(30));
    assert(set.get(10) == 100);
    assert(set.get(40) == 400);

    set.remove(10);
    assert(set.size() == 1);
    assert(!set.contains(10));
    assert(set.entity_at(0) == 40);
    assert(set.get(40) == 400);

    set.remove(40);
    assert(set.empty());
    assert(set.size() == 0);
    assert(!set.contains(40));

    // Re-insert previously removed entity
    set.insert(20, 222);
    assert(set.size() == 1);
    assert(set.contains(20));
    assert(set.get(20) == 222);
}

void test_clear_and_reserve() {
    my_std::SparseSet<int> set;
    set.reserve(32);
    set.reserve_sparse(128);
    assert(set.capacity() >= 32);
    assert(set.empty());

    for (uint32_t e = 0; e < 20; ++e) {
        set.insert(e * 3, static_cast<int>(e));
    }
    assert(set.size() == 20);
    const size_t cap_before_clear = set.capacity();

    set.clear();
    assert(set.empty());
    assert(set.size() == 0);
    assert(set.capacity() == cap_before_clear);
    for (uint32_t e = 0; e < 20; ++e) {
        assert(!set.contains(e * 3));
    }

    // Re-insert after clear
    set.insert(9, 777);
    assert(set.size() == 1);
    assert(set.contains(9));
    assert(set.get(9) == 777);
}

void test_iteration_and_ecs_workflow() {
    my_std::SparseSet<Position> positions;
    my_std::SparseSet<Health> healths;
    my_std::SparseSet<SlowEffect> slows;

    positions.insert(1, {0.0f, 0.0f});
    healths.insert(1, {50, 50});

    positions.insert(2, {10.0f, 0.0f});
    healths.insert(2, {100, 100});
    slows.insert(2, {0.5f, 3.0f});

    positions.insert(3, {20.0f, 0.0f});
    healths.insert(3, {30, 30});

    positions.insert(4, {30.0f, 0.0f});
    healths.insert(4, {80, 80});
    slows.insert(4, {0.25f, 1.5f});

    // Move all enemies forward, slowed enemies move slower
    const float base_speed = 10.0f;
    for (size_t i = 0; i < positions.size(); ++i) {
        const uint32_t entity = positions.entity_at(i);
        Position& pos = positions.component_at(i);
        float speed = base_speed;
        if (const SlowEffect* slow = slows.try_get(entity)) {
            speed *= slow->factor;
        }
        pos.x += speed;
    }

    assert(positions.get(1).x == 10.0f);
    assert(positions.get(2).x == 15.0f);
    assert(positions.get(3).x == 30.0f);
    assert(positions.get(4).x == 32.5f);

    for (Health& h : healths) {
        h.hp -= 60;
    }

    for (size_t i = healths.size(); i > 0; --i) {
        const size_t idx = i - 1;
        if (healths.component_at(idx).hp <= 0) {
            const uint32_t dead = healths.entity_at(idx);
            healths.remove(dead);
            positions.remove(dead);
            slows.remove(dead);
        }
    }

    // Entities 1 (hp -10) and 3 (hp -30) should be dead; 2 (hp 40) and 4 (hp 20) alive
    assert(healths.size() == 2);
    assert(positions.size() == 2);
    assert(!healths.contains(1) && !positions.contains(1));
    assert(!healths.contains(3) && !positions.contains(3));
    assert(healths.contains(2) && healths.get(2).hp == 40);
    assert(healths.contains(4) && healths.get(4).hp == 20);

    const my_std::SparseSet<Health>& chealths = healths;
    assert(chealths.cbegin() + 2 == chealths.cend());
    assert(chealths.entities().size() == 2);
    assert(chealths.components().size() == 2);
    assert(chealths.data() != nullptr);
}

void test_copy_and_move() {
    my_std::SparseSet<int> a;
    a.insert(2, 20);
    a.insert(7, 70);
    a.insert(15, 150);

    // Copy constructor
    my_std::SparseSet<int> b(a);
    assert(b.size() == 3);
    assert(b.get(7) == 70);
    b.get(7) = 999;
    assert(a.get(7) == 70); // Deep copy

    // Copy assignment
    my_std::SparseSet<int> c;
    c.insert(1, 10);
    c = a;
    assert(c.size() == 3);
    assert(!c.contains(1));
    assert(c.get(15) == 150);
    c.remove(2);
    assert(a.contains(2));

    // Copy empty set
    my_std::SparseSet<int> empty_set;
    my_std::SparseSet<int> empty_copy(empty_set);
    assert(empty_copy.empty());

    // Move constructor
    my_std::SparseSet<int> d(std::move(a));
    assert(d.size() == 3);
    assert(d.get(2) == 20);
    assert(a.empty());

    // Move assignment
    my_std::SparseSet<int> e;
    e = std::move(d);
    assert(e.size() == 3);
    assert(e.get(15) == 150);
    assert(d.empty());
}

void test_stress_insert_remove() {
    my_std::SparseSet<uint32_t> set;
    constexpr uint32_t count = 5000;

    for (uint32_t e = 0; e < count; ++e) {
        set.insert(e, e * 3 + 1);
    }
    assert(set.size() == count);

    // Remove all even entities
    for (uint32_t e = 0; e < count; e += 2) {
        set.remove(e);
    }
    assert(set.size() == count / 2);

    for (uint32_t e = 0; e < count; ++e) {
        if (e % 2 == 0) {
            assert(!set.contains(e));
        } else {
            assert(set.contains(e));
            assert(set.get(e) == e * 3 + 1);
            assert(set.entity_at(set.index_of(e)) == e);
        }
    }

    // Re-insert even entities with new values
    for (uint32_t e = 0; e < count; e += 2) {
        set.insert(e, e * 5);
    }
    assert(set.size() == count);
    for (uint32_t e = 0; e < count; ++e) {
        assert(set.contains(e));
        assert(set.get(e) == (e % 2 == 0 ? e * 5 : e * 3 + 1));
    }

    set.clear();
    assert(set.empty());
}

}

int main() {
    test_default_state();
    test_insert_lookup_and_overwrite();
    test_remove_swap_and_pop();
    test_clear_and_reserve();
    test_iteration_and_ecs_workflow();
    test_copy_and_move();
    test_stress_insert_remove();

    std::cout << "All SparseSet tests passed!\n";
    return 0;
}

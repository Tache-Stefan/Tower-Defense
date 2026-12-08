#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

#include "core/Vector.hpp"

namespace my_std {

    template<typename T>
    class SparseSet {
    public:
        using Entity = uint32_t;
        using iterator = T*;
        using const_iterator = const T*;

        static constexpr Entity INVALID_INDEX = 0xFFFFFFFFu;

        SparseSet() = default;

        T& insert(const Entity entity, const T& value = T());
        void remove(const Entity entity) noexcept;

        void clear() noexcept;
        void reserve(const size_t dense_cap);
        void reserve_sparse(const size_t sparse_cap);

        inline bool contains(const Entity entity) const noexcept {
            return entity < m_sparse.size() && m_sparse[entity] != INVALID_INDEX;
        }
        inline bool empty() const noexcept { return m_dense.empty(); }
        inline size_t size() const noexcept { return m_dense.size(); }
        inline size_t capacity() const noexcept { return m_data.capacity(); }

        inline T& get(const Entity entity) noexcept { return m_data[m_sparse[entity]]; }
        inline const T& get(const Entity entity) const noexcept { return m_data[m_sparse[entity]]; }
        inline T& operator[](const Entity entity) noexcept { return m_data[m_sparse[entity]]; }
        inline const T& operator[](const Entity entity) const noexcept { return m_data[m_sparse[entity]]; }

        T* try_get(const Entity entity) noexcept;
        const T* try_get(const Entity entity) const noexcept;

        inline Entity index_of(const Entity entity) const noexcept {
            return contains(entity) ? m_sparse[entity] : INVALID_INDEX;
        }

        inline Entity entity_at(const size_t dense_index) const noexcept { return m_dense[dense_index]; }
        inline T& component_at(const size_t dense_index) noexcept { return m_data[dense_index]; }
        inline const T& component_at(const size_t dense_index) const noexcept { return m_data[dense_index]; }

        inline const Vector<Entity>& entities() const noexcept { return m_dense; }
        inline Vector<T>& components() noexcept { return m_data; }
        inline const Vector<T>& components() const noexcept { return m_data; }

        inline T* data() noexcept { return m_data.data(); }
        inline const T* data() const noexcept { return m_data.data(); }

        inline iterator begin() noexcept { return m_data.begin(); }
        inline iterator end() noexcept { return m_data.end(); }
        inline const_iterator begin() const noexcept { return m_data.begin(); }
        inline const_iterator end() const noexcept { return m_data.end(); }
        inline const_iterator cbegin() const noexcept { return m_data.cbegin(); }
        inline const_iterator cend() const noexcept { return m_data.cend(); }

        SparseSet(const SparseSet& other) = default;
        SparseSet& operator=(const SparseSet& other) = default;

        SparseSet(SparseSet&& other) noexcept = default;
        SparseSet& operator=(SparseSet&& other) noexcept = default;

        ~SparseSet() = default;

    private:
        Vector<Entity> m_sparse;
        Vector<Entity> m_dense;
        Vector<T> m_data;
        static constexpr size_t m_INIT_SPARSE_CAP = 16;
    };

    template<typename T>
    T& SparseSet<T>::insert(const Entity entity, const T& value) {
        if (contains(entity)) {
            m_data[m_sparse[entity]] = value;
            return m_data[m_sparse[entity]];
        }

        const size_t needed = static_cast<size_t>(entity) + 1;
        if (needed > m_sparse.size()) {
            if (needed > m_sparse.capacity()) {
                size_t new_cap = m_sparse.capacity() == 0 ? m_INIT_SPARSE_CAP : m_sparse.capacity() * 2;
                while (new_cap < needed) {
                    new_cap *= 2;
                }
                m_sparse.reserve(new_cap);
            }
            m_sparse.resize(needed, INVALID_INDEX);
        }

        m_sparse[entity] = static_cast<Entity>(m_dense.size());
        m_dense.push_back(entity);
        m_data.push_back(value);
        return m_data.back();
    }

    template<typename T>
    void SparseSet<T>::remove(const Entity entity) noexcept {
        if (!contains(entity)) return;

        const Entity dense_idx = m_sparse[entity];
        const Entity last_idx = static_cast<Entity>(m_dense.size() - 1);

        if (dense_idx != last_idx) {
            const Entity last_entity = m_dense[last_idx];
            m_dense[dense_idx] = last_entity;
            m_data[dense_idx] = std::move(m_data[last_idx]);
            m_sparse[last_entity] = dense_idx;
        }

        m_dense.pop_back();
        m_data.pop_back();
        m_sparse[entity] = INVALID_INDEX;
    }

    template<typename T>
    void SparseSet<T>::clear() noexcept {
        for (size_t i = 0; i < m_dense.size(); ++i) {
            m_sparse[m_dense[i]] = INVALID_INDEX;
        }
        m_dense.clear();
        m_data.clear();
    }

    template<typename T>
    void SparseSet<T>::reserve(const size_t dense_cap) {
        m_dense.reserve(dense_cap);
        m_data.reserve(dense_cap);
    }

    template<typename T>
    void SparseSet<T>::reserve_sparse(const size_t sparse_cap) {
        m_sparse.reserve(sparse_cap);
    }

    template<typename T>
    T* SparseSet<T>::try_get(const Entity entity) noexcept {
        if (!contains(entity)) return nullptr;
        return &m_data[m_sparse[entity]];
    }

    template<typename T>
    const T* SparseSet<T>::try_get(const Entity entity) const noexcept {
        if (!contains(entity)) return nullptr;
        return &m_data[m_sparse[entity]];
    }

}

#pragma once

#include <algorithm>
#include <cstddef>

namespace my_std {

    template<typename T>
    class Vector {
    public:
        using iterator = T*;
        using const_iterator = const T*;

        Vector() = default;

        void push_back(const T& value);
        void pop_back() noexcept;

        inline void clear() noexcept { m_size = 0; }
        void reserve(const size_t new_cap);
        void resize(const size_t new_size, const T& value = T());

        inline bool empty() const noexcept { return m_size == 0; }
        inline size_t size() const noexcept { return m_size; }
        inline size_t capacity() const noexcept { return m_capacity; }

        inline iterator begin() noexcept { return m_data; }
        inline iterator end() noexcept { return m_data + m_size; }
        inline const_iterator begin() const noexcept { return m_data; }
        inline const_iterator end() const noexcept { return m_data + m_size; }
        inline const_iterator cbegin() const noexcept { return m_data; }
        inline const_iterator cend() const noexcept { return m_data + m_size; }

        T* data() noexcept { return m_data; }
        const T* data() const noexcept { return m_data; }
        T& operator[](const size_t index) noexcept { return m_data[index]; }
        const T& operator[](const size_t index) const noexcept { return m_data[index]; }
        T& front() noexcept { return m_data[0]; }
        const T& front() const noexcept { return m_data[0]; }
        T& back() noexcept { return m_data[m_size - 1]; }
        const T& back() const noexcept { return m_data[m_size - 1]; }

        Vector(const Vector& other);
        Vector& operator=(const Vector& other);

        Vector(Vector&& other) noexcept;
        Vector& operator=(Vector&& other) noexcept;

        ~Vector() { delete[] m_data; }

    private:
        T* m_data{ nullptr };
        size_t m_size{ 0 };
        size_t m_capacity{ 0 };
        static constexpr size_t m_INIT_CAP = 16;
    };

    template<typename T>
    void Vector<T>::push_back(const T& value) {
        if (m_size >= m_capacity) {
            reserve(m_capacity == 0 ? m_INIT_CAP : m_capacity * 2);
        }

        m_data[m_size++] = value;
    }

    template<typename T>
    void Vector<T>::pop_back() noexcept {
        if (m_size > 0) --m_size;
    }

    template<typename T>
    void Vector<T>::reserve(const size_t new_cap) {
        if (new_cap <= m_capacity) return;

        T* new_data = new T[new_cap];
        std::copy(m_data, m_data + m_size, new_data);
        delete[] m_data;
        m_data = new_data;
        m_capacity = new_cap;
    }

    template<typename T>
    void Vector<T>::resize(const size_t new_size, const T& value) {
        if (new_size > m_capacity) {
            reserve(new_size);
        }
        for (size_t i = m_size; i < new_size; ++i) {
            m_data[i] = value;
        }
        m_size = new_size;
    }

    template<typename T>
    Vector<T>::Vector(const Vector& other)
        : m_data(other.m_capacity ? new T[other.m_capacity] : nullptr),
          m_size(other.m_size),
          m_capacity(other.m_capacity) {
        std::copy(other.m_data, other.m_data + m_size, m_data);
    }

    template<typename T>
    Vector<T>& Vector<T>::operator=(const Vector& other) {
        if (this == &other) return *this;

        delete[] m_data;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        m_data = m_capacity ? new T[m_capacity] : nullptr;
        std::copy(other.m_data, other.m_data + m_size, m_data);
        return *this;
    }

    template<typename T>
    Vector<T>::Vector(Vector&& other) noexcept
        : m_data(other.m_data),
          m_size(other.m_size),
          m_capacity(other.m_capacity) {
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
    }

    template<typename T>
    Vector<T>& Vector<T>::operator=(Vector&& other) noexcept {
        if (this == &other) return *this;

        delete[] m_data;
        m_data = other.m_data;
        m_size = other.m_size;
        m_capacity = other.m_capacity;
        other.m_data = nullptr;
        other.m_size = 0;
        other.m_capacity = 0;
        return *this;
    }

}

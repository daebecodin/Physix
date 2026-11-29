#pragma once

#include <array>
#include <type_traits>

enum VecCoordinates { kX = 0, kY = 1, kZ = 2 };

/** @brief Three coordinates shared by the float and double physics paths. */
template <typename T>
class Vector
{
    static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>);
    std::array<T, 3> m_data{};

public:
    Vector() = default;
    Vector(std::array<T, 3> coordinates) : m_data(coordinates) {}
    Vector(T x, T y, T z) : m_data{x, y, z} {}
    // Preserve the existing single-coordinate constructor: (x, 0, 0).
    Vector(const T& first_coordinate) : m_data{first_coordinate, T{}, T{}} {}

    const T& operator[](int i) const { return m_data[i]; }
    T& operator[](int i) { return m_data[i]; }

    template <int i>
    const T& get() const
    {
        static_assert(i >= 0 && i < 3, "Invalid index");
        return m_data[i];
    }

    template <int i>
    T& get()
    {
        static_assert(i >= 0 && i < 3, "Invalid index");
        return m_data[i];
    }

    const std::array<T, 3>& data() const { return m_data; }
    static Vector unit(int i) { return Vector(i == 0, i == 1, i == 2); }

    // Coordinate access and arithmetic used by the orbital library.
    T getX() const { return m_data[0]; }
    T getY() const { return m_data[1]; }
    T getZ() const { return m_data[2]; }
    Vector& operator+=(const Vector& other)
    {
        for (int i = 0; i < 3; ++i) m_data[i] += other[i];
        return *this;
    }
    Vector operator*(T scalar) const
    {
        return {m_data[0] * scalar, m_data[1] * scalar, m_data[2] * scalar};
    }
};

template <typename T>
struct IsVectorType { static constexpr bool is_vec = false; };

template <typename T>
struct IsVectorType<Vector<T>> { static constexpr bool is_vec = true; };

template <typename T>
constexpr bool IsVector = IsVectorType<T>::is_vec;

#pragma once

/**
 * @file
 * @brief Three-component vectors and their type traits.
 */

#include <array>
#include <type_traits>

namespace math
{
    /** @brief Axis indices in x, y, z storage order. */
    enum VecCoordinates { kX = 0, kY = 1, kZ = 2 };

    /**
     * @brief Three coordinates shared by the float and double physics paths.
     * @tparam T Coordinate type, either float or double.
     */
    template <typename T>
    class Vector
    {
        static_assert(std::is_same_v<T, float> || std::is_same_v<T, double>);
        std::array<T, 3> m_data{};

    public:
        /** @brief Creates a vector with all three coordinates set to zero. */
        Vector() = default;

        /**
         * @brief Creates a vector from an array.
         * @param coordinates Values in x, y, z order.
         */
        Vector(std::array<T, 3> coordinates) : m_data(coordinates) {}

        /**
         * @brief Creates a vector from three coordinates.
         * @param x First coordinate.
         * @param y Second coordinate.
         * @param z Third coordinate.
         */
        Vector(T x, T y, T z) : m_data{x, y, z} {}

        /**
         * @brief Creates a vector along the x-axis.
         * @param first_coordinate Value for x. The other coordinates are zero.
         */
        Vector(const T& first_coordinate) : m_data{first_coordinate, T{}, T{}} {}

        /**
         * @brief Reads a coordinate by index.
         * @param i Axis index from 0 to 2.
         * @return A read-only reference to the coordinate.
         */
        const T& operator[](int i) const { return m_data[i]; }

        /**
         * @brief Accesses a coordinate by index.
         * @param i Axis index from 0 to 2.
         * @return A writable reference to the coordinate.
         */
        T& operator[](int i) { return m_data[i]; }

        /**
         * @brief Reads a coordinate using a compile-time index.
         * @tparam i Axis index from 0 to 2.
         * @return A read-only reference to the coordinate.
         */
        template <int i>
        const T& get() const
        {
            static_assert(i >= 0 && i < 3, "Invalid index");
            return m_data[i];
        }

        /**
         * @brief Accesses a coordinate using a compile-time index.
         * @tparam i Axis index from 0 to 2.
         * @return A writable reference to the coordinate.
         */
        template <int i>
        T& get()
        {
            static_assert(i >= 0 && i < 3, "Invalid index");
            return m_data[i];
        }

        /**
         * @brief Exposes the underlying coordinate array.
         * @return A read-only reference in x, y, z order.
         */
        const std::array<T, 3>& data() const { return m_data; }

        /**
         * @brief Creates a unit vector along a coordinate axis.
         * @param i Axis index from 0 to 2.
         * @return The selected unit vector, or the zero vector for another index.
         */
        static Vector unit(int i) { return Vector(i == 0, i == 1, i == 2); }

        // Coordinate access and arithmetic used by the orbital library.
        /**
         * @brief Reads the first coordinate.
         * @return The x coordinate by value.
         */
        T getX() const { return m_data[0]; }
        /**
         * @brief Reads the second coordinate.
         * @return The y coordinate by value.
         */
        T getY() const { return m_data[1]; }
        /**
         * @brief Reads the third coordinate.
         * @return The z coordinate by value.
         */
        T getZ() const { return m_data[2]; }

        /**
         * @brief Adds another vector component by component.
         * @param other Vector to add.
         * @return A reference to the updated vector.
         */
        Vector& operator+=(const Vector& other)
        {
            for (int i = 0; i < 3; ++i) m_data[i] += other[i];
            return *this;
        }
        /**
         * @brief Scales a vector by a scalar.
         * @param scalar Multiplier for every coordinate.
         * @return The scaled vector by value.
         */
        Vector operator*(T scalar) const
        {
            return {m_data[0] * scalar, m_data[1] * scalar, m_data[2] * scalar};
        }
    };

    /** @brief Double-precision vector used by the orbital API. */
    using Vec3 = Vector<double>;

    /**
     * @brief Type trait that identifies instances of Vector.
     * @tparam T Type to inspect.
     */
    template <typename T>
    struct IsVectorType { static constexpr bool is_vec = false; };

    /** @brief Specialization for Vector types. */
    template <typename T>
    struct IsVectorType<Vector<T>> { static constexpr bool is_vec = true; };

    /**
     * @brief Boolean value of the Vector type trait.
     * @tparam T Type to inspect.
     */
    template <typename T>
    constexpr bool IsVector = IsVectorType<T>::is_vec;
}

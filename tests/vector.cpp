/**
 * @file
 * @brief Compatibility checks for the supported vector types.
 */

#include "math/vector3.h"
#include "vec3.h"
#include <stdexcept>
#include <type_traits>

/**
 * @brief Checks construction, component access, and arithmetic for a vector type.
 * @tparam T Component type under test.
 * @throws std::runtime_error If the vector results differ from the expected values.
 */
template <class T>
void check_vector()
{
    math::Vector<T> zero;
    math::Vector<T> first(T{2});
    math::Vector<T> vector(std::array<T, 3>{1, 2, 3});
    vector.template get<1>() = 4;
    vector += math::Vector<T>::unit(math::kZ) * T{2};
    if (zero[0] != 0 || zero[1] != 0 || zero[2] != 0 ||
        first[0] != 2 || first[1] != 0 || first[2] != 0 ||
        vector.getX() != 1 || vector.getY() != 4 || vector.getZ() != 5)
        throw std::runtime_error("Vector compatibility regression");
}

/**
 * @brief Runs the vector compatibility checks for float and double.
 * @return Zero when the checks complete successfully.
 */
int main()
{
    static_assert(std::is_same_v<Vec3, math::Vector<double>>);
    static_assert(math::IsVector<math::Vector<float>> && !math::IsVector<float>);
    check_vector<float>();
    check_vector<double>();
}

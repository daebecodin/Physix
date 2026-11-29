#include "bodies/vector3.h"
#include "vec3.h"
#include <stdexcept>
#include <type_traits>

template <class T>
void check_vector()
{
    Vector<T> zero;
    Vector<T> first(T{2});
    Vector<T> vector(std::array<T, 3>{1, 2, 3});
    vector.template get<1>() = 4;
    vector += Vector<T>::unit(kZ) * T{2};
    if (zero[0] != 0 || zero[1] != 0 || zero[2] != 0 ||
        first[0] != 2 || first[1] != 0 || first[2] != 0 ||
        vector.getX() != 1 || vector.getY() != 4 || vector.getZ() != 5)
        throw std::runtime_error("Vector compatibility regression");
}

int main()
{
    static_assert(std::is_same_v<Vec3, Vector<double>>);
    static_assert(IsVector<Vector<float>> && !IsVector<float>);
    check_vector<float>();
    check_vector<double>();
}

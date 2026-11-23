#include <cmath>
#include "contracts.hpp"

float Derivative(float A, float deltaX)
{
    double point = A;
    return (std::cos(point + deltaX) - std::cos(point - deltaX)) / (2.0 * deltaX);
}

float Square(float A, float B)
{
    return static_cast<double>(A) * B / 2.0;
}

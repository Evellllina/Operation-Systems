#include <cmath>
#include "contracts.hpp"

float Derivative(float A, float deltaX)
{
    double point = A;
    return (std::cos(point + deltaX) - std::cos(point)) / deltaX;
}

float Square(float A, float B)
{
    return A * B;
}

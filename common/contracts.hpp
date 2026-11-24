#ifndef CONTRACTS_H
#define CONTRACTS_H

extern "C" {
#if defined(_WIN32) && defined(LAB5_BUILD_LIBRARY)
#define LAB5_API __declspec(dllexport)
#elif defined(_WIN32)
#define LAB5_API __declspec(dllimport)
#else
#define LAB5_API
#endif

LAB5_API float Derivative(float A, float deltaX);
LAB5_API float Square(float A, float B);
}

#endif

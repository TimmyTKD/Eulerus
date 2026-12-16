#pragma once

#include <cassert>
#include <cmath>
#include <complex>
#include <numbers>

#include "combinatorics.hpp"

namespace eulerus::calculus {
    /* -------------------------------------------------------------------------- */
    /*                     Single-Variable Numerical Calculus                     */
    /* -------------------------------------------------------------------------- */

    /**
     * @brief Numerically integrate a single-variable function `f` over the interval `[a, b]`
     * 
     * @tparam T Data type of the function's arguments
     * @tparam Func Function type
     * @param f Function to integrate
     * @param a Lower bound of the integration interval
     * @param b Upper bound of the integration interval
     * @param iterations Number of subintervals used for the numerical integration
     */
    template <typename T, typename Func>
    requires requires (Func f, T a, T b, double c) {(f(a) - f(b)) / c;}
    auto integrate(Func f, T a, T b, int iterations = 2000) {
        assert(iterations > 0);
        
        // Ensure an even number of subintervals for Simpson's 1/3 rule
        if (iterations % 2 != 0) iterations++; 

        auto dx = (b - a) / (double)iterations;
        auto dx_mid = dx / 2.0;

        // Approximate the integral using the composite Simpson's 1/3 rule 
        auto result = f(a) - f(b);
        for (int i = 0; i < iterations; i++) {
            auto x = a + i * dx;
            result += 4.0 * f(x + dx_mid);
            result += 2.0 * f(x + dx);
        }

        return result * dx_mid / 3.0;
    }

    /**
     * @brief Numerically differentiate a single-variable function `f` at the value `x`
     * 
     * @tparam T Data type of the function's arguments
     * @tparam Func Function type
     * @param f Function to differentiate
     * @param x Value to differentiate the function at
     * @param increment Increment between values for the numerical differentiation. Should be kept small to improve accuracy, but not too small to avoid floating-point errors
     */
    template <typename T, typename Func>
    requires requires (Func f, T a, T b, double c) {(f(a) - f(b)) / c;}
    auto differentiate(Func f, T x, double increment = 1e-4) {
        assert(increment > 0);

        // Approximate the derivative using the five-point stencil method
        return (-f(x + 2.0 * increment) + 8.0 * f(x + increment) - 8.0 * f(x - increment) + f(x - 2.0 * increment)) / (12.0 * increment);
    }

    /**
     * @brief Numerically differentiate a single-variable function `f` at the value `x` to the `n`th order
     * 
     * @tparam T Data type of the function's arguments
     * @tparam Func Function type
     * @param f Function to differentiate
     * @param x Value to differentiate the function at
     * @param n Order of the derivative
     * @param increment Increment between values for the numerical differentiation. Should be kept small to improve accuracy, but not too small to avoid floating-point errors
     */
    template <typename T, typename Func>
    requires requires (Func f, T a, T b, double c) {(f(a) - f(b)) / c;}
    auto differentiate_n(Func f, T x, int n, double increment = 0) {
        assert(n > 0);

        // Automatically determine an appropriate increment if one is not provided
        if (increment <= 0) {
            increment = std::pow(1e-16, 1.0 / (n + 1));
        }

        auto scale_factor = std::pow(increment, n);

        // Approximate the `n`th derivative using the finite difference method
        auto result = (n % 2 == 1 ? -1.0 : 1.0) * (f(x) - n * f(x + increment)) / scale_factor;
        for (int k = 2; k <= n; k++) {
            result += ((n - k) % 2 == 1 ? -1.0 : 1.0) * combinatorics::nCr(n, k) * f(x + k * increment) / scale_factor;
        }

        return result;
    }

    /**
     * @brief Numerically calculate the complex `n`th derivative of a single-variable complex-valued function `f` at the value `x`, using Cauchy's integral formula
     * 
     * @tparam T Data type of the function's arguments
     * @tparam Func Function type
     * @param f Complex-valued function to differentiate
     * @param x Value to differentiate the function at
     * @param n Order of the derivative
     * @param r Radius of the integration contour. The optimal radius depends on the function and derivative order, and should be chosen so that the contour does not contain singularities of the function
     * @param iterations Number of subintervals for the numerical contour integration
     */
    template <typename T, typename Func>
    requires requires (Func f, T a, std::complex<double> z) {f(z + a) / z;}
    auto differentiate_cauchy(Func f, T x, int n = 1, double r = 1.0, int iterations = 20) {
        assert(n >= 0);
        assert(r > 0.0);
        assert(iterations > 0);

        double two_pi = 2.0 * std::numbers::pi;

        // Note: this value will likely overflow for large `n`
        double n_factorial = 1.0;
        for (int i = 2; i <= n; i++) {
            n_factorial *= i;
        }

        // Integrand of the Cauchy integral formula for the `n`th derivative of `f` at `x`
        auto F = [&f, &x, &n, &r](auto t) { 
            auto z = r * std::exp(std::complex(0.0, t));
            auto z_n = std::pow(r, n) * std::exp(std::complex(0.0, n * t));
            return f(z + x) / z_n; 
        };

        // Note: if `f` returns complex values, this returns the complex (both real and imaginary) value of the derivative
        return integrate(F, 0.0, two_pi, iterations) * n_factorial / two_pi; 
    }
}
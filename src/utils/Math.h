#ifndef MATH_H_
#define MATH_H_

#pragma once

#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <vector>

/**
 * @brief Fit the straight line y = alpha + beta * x to data points using the method of least squares.
 *
 * The sums are computed relative to the mean values of x and y. This avoids the loss of precision for x values, which
 * are large compared to their differences.
 *
 * If all x values are equal the slope is not defined. Then beta is set to 0 and alpha to the mean value of y.
 * Without any data points both are set to 0.
 *
 * Reference: https://en.wikipedia.org/wiki/Simple_linear_regression
 *
 * @tparam T1 type of the data points
 * @tparam T2 floating point type used for the computation and the results
 * @param[in] x x values of the data points
 * @param[in] y y values of the data points, must have the same size as x
 * @param[out] alpha intercept of the line
 * @param[out] beta slope of the line
 * @throws std::invalid_argument if x and y have different sizes
 */
template<typename T1, typename T2>
inline void LinearRegression(const std::vector<T1>& x, const std::vector<T1>& y, T2& alpha, T2& beta)
{
	if (x.size() != y.size()) {
		throw std::invalid_argument("LinearRegression: x and y must have the same size");
	}

	alpha = 0.;
	beta = 0.;
	if (x.empty()) {
		return;
	}

	const T2 n = static_cast<T2>(x.size());
	const T2 avgx = std::accumulate(x.begin(), x.end(), T2(0)) / n;
	const T2 avgy = std::accumulate(y.begin(), y.end(), T2(0)) / n;

	T2 sumdxdy = 0.;
	T2 sumdx2 = 0.;
	for (std::size_t i = 0; i < x.size(); ++i) {
		const T2 dx = x[i] - avgx;
		sumdxdy += dx * (y[i] - avgy);
		sumdx2 += dx * dx;
	}

	if (sumdx2 > 0.) {
		beta = sumdxdy / sumdx2;
	}
	alpha = avgy - beta * avgx;
}

/**
 * @brief Check whether two floats are within some maximum relative difference.
 * Used to check for equality while taking floating-point errors into account.
 * 
 * Taken from AutoPas - src/autopas/utils/Math.h
 * 
 * @param a 
 * @param b 
 * @param maxRelativeDifference optional, default value 1e-9
 * @return true 
 * @return false 
 */
bool isNearRel(double a, double b, double maxRelativeDifference = 1e-9);

/**
 * @brief Find whether an int is positive or negative (zero is positive).
 * 
 * @param n the number to be checked
 * @return int -1 if the number is negative, and 1 otherwise
 */
short int findSign(int n);
#endif /* MATH_H_ */

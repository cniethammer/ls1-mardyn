#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <stdexcept>
#include <vector>

#include "utils/Math.h"

using Catch::Matchers::WithinRel;

TEST_CASE("LinearRegression() finds the line through points on a line", "[Math]") {
	const std::vector<double> x{1., 2., 4.};
	const std::vector<double> y{1., -1., -5.};
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(x, y, intercept, slope);
	CHECK_THAT(intercept, WithinRel(3., 1e-14));
	CHECK_THAT(slope, WithinRel(-2., 1e-14));
}

TEST_CASE("LinearRegression() finds the least squares fit for scattered points", "[Math]") {
	const std::vector<double> x{1., 2., 3., 4.};
	const std::vector<double> y{6., 5., 7., 10.};
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(x, y, intercept, slope);
	CHECK_THAT(intercept, WithinRel(3.5, 1e-14));
	CHECK_THAT(slope, WithinRel(1.4, 1e-14));
}

TEST_CASE("LinearRegression() accepts integer data points", "[Math]") {
	const std::vector<unsigned long> x{1, 2, 3};
	const std::vector<unsigned long> y{7, 5, 3};
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(x, y, intercept, slope);
	CHECK_THAT(intercept, WithinRel(9., 1e-14));
	CHECK_THAT(slope, WithinRel(-2., 1e-14));
}

TEST_CASE("LinearRegression() is precise for x values much larger than their differences", "[Math]") {
	const std::vector<double> x{1e8, 1e8 + 1., 1e8 + 2.};
	const std::vector<double> y{1., 2., 3.};
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(x, y, intercept, slope);
	CHECK_THAT(intercept, WithinRel(1. - 1e8, 1e-14));
	CHECK_THAT(slope, WithinRel(1., 1e-14));
}

TEST_CASE("LinearRegression() returns the mean value of y if all x values are equal", "[Math]") {
	const std::vector<double> x{2., 2.};
	const std::vector<double> y{1., 4.};
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(x, y, intercept, slope);
	CHECK(intercept == 2.5);
	CHECK(slope == 0.);
}

TEST_CASE("LinearRegression() returns zeros without data points", "[Math]") {
	const std::vector<double> empty;
	double intercept = -9.;
	double slope = -9.;
	LinearRegression(empty, empty, intercept, slope);
	CHECK(intercept == 0.);
	CHECK(slope == 0.);
}

TEST_CASE("LinearRegression() throws if x and y have different sizes", "[Math]") {
	const std::vector<double> two{1., 2.};
	const std::vector<double> three{1., 2., 3.};
	double intercept = -9.;
	double slope = -9.;
	CHECK_THROWS_AS(LinearRegression(two, three, intercept, slope), std::invalid_argument);
	CHECK_THROWS_AS(LinearRegression(three, two, intercept, slope), std::invalid_argument);
}

TEST_CASE("isNearRel() compares relative to the larger number", "[Math]") {
	CHECK(isNearRel(1000., 1000.5, 1e-3));
	CHECK(isNearRel(1000.5, 1000., 1e-3));
	CHECK(isNearRel(-1000., -1000.5, 1e-3));
	CHECK_FALSE(isNearRel(1000., 1002., 1e-3));
	CHECK_FALSE(isNearRel(1000., -1000., 1e-3));
}

TEST_CASE("isNearRel() allows a relative difference of 1e-9 by default", "[Math]") {
	CHECK(isNearRel(1., 1. + 1e-10));
	CHECK_FALSE(isNearRel(1., 1. + 1e-8));
}

TEST_CASE("isNearRel() accepts only 0 itself as near 0", "[Math]") {
	CHECK(isNearRel(0., 0.));
	CHECK_FALSE(isNearRel(0., 1e-300));
}

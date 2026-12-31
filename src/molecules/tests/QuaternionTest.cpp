/** @file QuaternionTest.cpp
 * @brief Catch2 unit tests for the Quaternion class.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>

#include "molecules/Quaternion.h"

using Catch::Matchers::WithinAbs;

namespace {

constexpr double pi = std::numbers::pi;
constexpr double tolerance = 1e-14;

void checkVector(const std::array<double, 3>& v, double x, double y, double z) {
	CHECK_THAT(v[0], WithinAbs(x, tolerance));
	CHECK_THAT(v[1], WithinAbs(y, tolerance));
	CHECK_THAT(v[2], WithinAbs(z, tolerance));
}

void checkQuaternion(const Quaternion& q, double qw, double qx, double qy, double qz) {
	CHECK_THAT(q.qw(), WithinAbs(qw, tolerance));
	CHECK_THAT(q.qx(), WithinAbs(qx, tolerance));
	CHECK_THAT(q.qy(), WithinAbs(qy, tolerance));
	CHECK_THAT(q.qz(), WithinAbs(qz, tolerance));
}

}  // namespace

TEST_CASE("Default quaternion does not rotate", "[Quaternion]") {
	const Quaternion q;
	checkQuaternion(q, 1., 0., 0., 0.);
	checkVector(q.rotate({1., -2., 3.}), 1., -2., 3.);
}

TEST_CASE("Quaternion is created from rotation angle and axis", "[Quaternion]") {
	SECTION("rotation by 90 degrees around the z axis") {
		const Quaternion q(pi / 2., {0., 0., 1.});
		checkQuaternion(q, std::sqrt(0.5), 0., 0., std::sqrt(0.5));
	}
	SECTION("the length of the axis vector has no influence") {
		const Quaternion q(2. * pi / 3., {5., 5., 5.});
		checkQuaternion(q, 0.5, 0.5, 0.5, 0.5);
	}
}

TEST_CASE("Quaternions are added component by component", "[Quaternion]") {
	const Quaternion a(1., -2., 3., -4.);
	const Quaternion b(10., 20., 30., 40.);
	SECTION("operator+") {
		checkQuaternion(a + b, 11., 18., 33., 36.);
		checkQuaternion(a, 1., -2., 3., -4.);
	}
	SECTION("operator+=") {
		Quaternion q = a;
		q += b;
		checkQuaternion(q, 11., 18., 33., 36.);
	}
}

TEST_CASE("Quaternions are multiplied and divided by a number", "[Quaternion]") {
	const Quaternion a(1., -2., 3., -4.);
	SECTION("operator*") {
		checkQuaternion(a * 2., 2., -4., 6., -8.);
		checkQuaternion(2. * a, 2., -4., 6., -8.);
	}
	SECTION("operator*=") {
		Quaternion q = a;
		q *= 2.;
		checkQuaternion(q, 2., -4., 6., -8.);
	}
	SECTION("operator/") {
		checkQuaternion(a / 2., 0.5, -1., 1.5, -2.);
	}
	SECTION("operator/=") {
		Quaternion q = a;
		q /= 2.;
		checkQuaternion(q, 0.5, -1., 1.5, -2.);
	}
}

TEST_CASE("Product of the imaginary units", "[Quaternion]") {
	const Quaternion i(0., 1., 0., 0.);
	const Quaternion j(0., 0., 1., 0.);
	const Quaternion k(0., 0., 0., 1.);
	checkQuaternion(i * j, 0., 0., 0., 1.);
	checkQuaternion(j * k, 0., 1., 0., 0.);
	checkQuaternion(k * i, 0., 0., 1., 0.);
	checkQuaternion(j * i, 0., 0., 0., -1.);
	checkQuaternion(i * i, -1., 0., 0., 0.);
}

TEST_CASE("normalize() scales the quaternion to length one", "[Quaternion]") {
	Quaternion q(2., -4., 5., -6.);
	CHECK(q.magnitude2() == 81.);
	CHECK_FALSE(q.isNormalized());
	q.normalize();
	CHECK(q.isNormalized());
	checkQuaternion(q, 2. / 9., -4. / 9., 5. / 9., -6. / 9.);
}

TEST_CASE("isNormalized() only accepts rounding errors", "[Quaternion]") {
	CHECK(Quaternion(1., 0., 0., 0.).isNormalized());
	CHECK(Quaternion(1. + std::numeric_limits<double>::epsilon(), 0., 0., 0.).isNormalized());
	CHECK_FALSE(Quaternion(1. + 1e-14, 0., 0., 0.).isNormalized());
	CHECK_FALSE(Quaternion(1. - 1e-14, 0., 0., 0.).isNormalized());
	CHECK_FALSE(Quaternion(0., 0., 0., 0.).isNormalized());
}

TEST_CASE("rotate() follows the right-hand rule", "[Quaternion]") {
	const Quaternion q(pi / 2., {0., 0., 1.});
	checkVector(q.rotate({1., 0., 0.}), 0., 1., 0.);
	checkVector(q.rotate({0., 1., 0.}), -1., 0., 0.);
	checkVector(q.rotate({0., 0., 1.}), 0., 0., 1.);
	checkVector(q.rotate({0., 0., 0.}), 0., 0., 0.);
}

TEST_CASE("rotateinv() is the inverse of rotate()", "[Quaternion]") {
	Quaternion q(2., -4., 5., -6.);
	q.normalize();
	const std::array<double, 3> d{1., -2., 3.};
	checkVector(q.rotateinv(q.rotate(d)), 1., -2., 3.);

	Quaternion qinv = q;
	qinv.inverse();
	const std::array<double, 3> expected = q.rotateinv(d);
	checkVector(qinv.rotate(d), expected[0], expected[1], expected[2]);
}

TEST_CASE("Rotations in place give the same results", "[Quaternion]") {
	const Quaternion q(0.5, 0.5, 0.5, 0.5);
	std::array<double, 3> d{1., 2., 3.};
	SECTION("rotateInPlace") {
		q.rotateInPlace(d);
		checkVector(d, 3., 1., 2.);
	}
	SECTION("rotateinvInPlace") {
		q.rotateinvInPlace(d);
		checkVector(d, 2., 3., 1.);
	}
}

TEST_CASE("inverse() also inverts quaternions which are not normalized", "[Quaternion]") {
	const Quaternion q(2., -4., 5., -6.);
	Quaternion product = q;
	product.inverse();
	product *= q;
	checkQuaternion(product, 1., 0., 0., 0.);
}

TEST_CASE("Products combine rotations in the right order", "[Quaternion]") {
	const Quaternion rotationX(pi / 2., {1., 0., 0.});
	const Quaternion rotationZ(pi / 2., {0., 0., 1.});
	SECTION("operator*: rotationX is applied first") {
		const Quaternion q = rotationZ * rotationX;
		checkVector(q.rotate({0., 1., 0.}), 0., 0., 1.);
	}
	SECTION("operator*= multiplies from the right: rotationX is applied first") {
		Quaternion q = rotationZ;
		q *= rotationX;
		checkVector(q.rotate({0., 1., 0.}), 0., 0., 1.);
	}
	SECTION("multiply_left() multiplies from the left: rotationZ is applied first") {
		Quaternion q = rotationZ;
		q.multiply_left(rotationX);
		checkVector(q.rotate({0., 1., 0.}), -1., 0., 0.);
	}
}

TEST_CASE("Rotation matrices correspond to rotate() and rotateinv()", "[Quaternion]") {
	Quaternion q(2., -4., 5., -6.);
	q.normalize();
	double R[3][3];
	double Rinv[3][3];
	q.getRotMatrix(R);
	q.getRotinvMatrix(Rinv);
	for (int column = 0; column < 3; ++column) {
		std::array<double, 3> unitVector{0., 0., 0.};
		unitVector[column] = 1.;
		checkVector(q.rotate(unitVector), R[0][column], R[1][column], R[2][column]);
		checkVector(q.rotateinv(unitVector), Rinv[0][column], Rinv[1][column], Rinv[2][column]);
	}
}

TEST_CASE("differentiate() calculates the time derivative for an angular velocity", "[Quaternion]") {
	const Quaternion q(1., 2., 3., 4.);
	Quaternion dqdt;
	// 0.5 * (1 + 2i + 3j + 4k) * (5i + 6j + 7k)
	q.differentiate({5., 6., 7.}, dqdt);
	checkQuaternion(dqdt, -28., 1., 6., 2.);
}

TEST_CASE("isFinite() detects invalid components", "[Quaternion]") {
	const double nan = std::numeric_limits<double>::quiet_NaN();
	const double infinity = std::numeric_limits<double>::infinity();
	CHECK(Quaternion(1., 2., 3., 4.).isFinite());
	CHECK_FALSE(Quaternion(nan, 2., 3., 4.).isFinite());
	CHECK_FALSE(Quaternion(1., infinity, 3., 4.).isFinite());
	CHECK_FALSE(Quaternion(1., 2., -infinity, 4.).isFinite());
	CHECK_FALSE(Quaternion(1., 2., 3., nan).isFinite());
}

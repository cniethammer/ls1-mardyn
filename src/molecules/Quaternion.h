#ifndef QUATERNION_H_
#define QUATERNION_H_

#include <array>
#include <cassert>
#include <cmath>
#include <limits>

/** @brief Quaternion \f$ q = q_w + q_x i + q_y j + q_z k \f$
 *
 * A normalized quaternion represents a rotation in three dimensions: a rotation by the angle \f$ \alpha \f$ around the
 * unit vector \f$ n \f$ is given by \f$ q = \cos(\alpha/2) + \sin(\alpha/2) (n_x i + n_y j + n_z k) \f$.
 *
 * @author Martin Bernreuther
 */
class Quaternion {
public:
	/**
	 * @brief create a quaternion from its components, by default the identity (no rotation)
	 * @param[in] qw real part \f$ q_w \f$
	 * @param[in] qx coefficient \f$ q_x \f$ of i
	 * @param[in] qy coefficient \f$ q_y \f$ of j
	 * @param[in] qz coefficient \f$ q_z \f$ of k
	 */
	Quaternion(double qw = 1., double qx = 0., double qy = 0., double qz = 0.)
			: m_qw(qw), m_qx(qx), m_qy(qy), m_qz(qz) {
	}

	/**
	 * @brief create a quaternion, representing a rotation around a rotation axis (vector n) by an angle alpha
	 * @param[in] alpha_rad the rotation angle in radians
	 * @param[in] n         vector along the rotation axis, of any length except zero
	 */
	Quaternion(const double& alpha_rad, const std::array<double,3>& n);

	/** @return real part \f$ q_w \f$ */
	double qw() const { return m_qw; }
	/** @return coefficient \f$ q_x \f$ of i */
	double qx() const { return m_qx; }
	/** @return coefficient \f$ q_y \f$ of j */
	double qy() const { return m_qy; }
	/** @return coefficient \f$ q_z \f$ of k */
	double qz() const { return m_qz; }

	/** @return square of the magnitude: \f$ |q|^2 = q_w^2 + q_x^2 + q_y^2 + q_z^2 \f$ */
	double magnitude2() const {
		return m_qw * m_qw + m_qx * m_qx + m_qy * m_qy + m_qz * m_qz;
	}

	/** scale the quaternion to magnitude one, it must not be zero */
	void normalize() {
		*this /= std::sqrt(magnitude2());
	}

	/** replace the quaternion by its conjugate \f$ \bar{q} = q_w - q_x i - q_y j - q_z k \f$ */
	void conjugate() {
		m_qx = -m_qx;
		m_qy = -m_qy;
		m_qz = -m_qz;
	}

	/** replace the quaternion by its inverse \f$ q^{-1} = \bar{q} / |q|^2 \f$, it must not be zero */
	void inverse() {
		conjugate();
		*this /= magnitude2();
	}

	/**
	 * add a quaternion: \f$ this + q \f$
	 * @param[in] q the quaternion to be added
	 * @return reference to this quaternion
	 */
	Quaternion& operator+=(const Quaternion& q) {
		m_qw += q.m_qw;
		m_qx += q.m_qx;
		m_qy += q.m_qy;
		m_qz += q.m_qz;
		return *this;
	}

	/**
	 * multiply all components by a number
	 * @param[in] s the factor
	 * @return reference to this quaternion
	 */
	Quaternion& operator*=(double s) {
		m_qw *= s;
		m_qx *= s;
		m_qy *= s;
		m_qz *= s;
		return *this;
	}

	/**
	 * divide all components by a number
	 * @param[in] s the divisor, must not be zero
	 * @return reference to this quaternion
	 */
	Quaternion& operator/=(double s) {
		assert(s != 0.);
		return *this *= 1. / s;
	}

	/**
	 * multiply by a quaternion from the right: \f$ this \cdot q \f$, i.e. the rotation q is applied before this one
	 * @param[in] q the right factor
	 * @return reference to this quaternion
	 */
	Quaternion& operator*=(const Quaternion& q);

	/**
	 * multiply by a quaternion from the left: \f$ q \cdot this \f$, i.e. the rotation q is applied after this one
	 * @param[in] q the left factor
	 */
	void multiply_left(const Quaternion& q);

	/**
	 * apply the rotation represented by this quaternion to d: \f$ q d \bar{q} \f$
	 * @param[in] d the vector to be rotated
	 * @return result vector of the rotation
	 * @note the quaternion has to be normalized, otherwise the result is scaled by magnitude2()
	 */
	std::array<double, 3> rotate(const std::array<double, 3>& d) const;

	/**
	 * apply the rotation represented by this quaternion to d and store the result in d
	 * @param[in,out] d the vector to be rotated, on return the rotated vector
	 * @note the quaternion has to be normalized, otherwise the result is scaled by magnitude2()
	 */
	void rotateInPlace(std::array<double, 3>& d) const {
		std::array<double, 3> dcopy = d;
		d = rotate(dcopy);
	}

	/**
	 * apply the inverse of the rotation represented by this quaternion to d: \f$ \bar{q} d q \f$
	 * @param[in] d the vector to be rotated
	 * @return result vector of the inverse rotation
	 * @note the quaternion has to be normalized, otherwise the result is scaled by magnitude2()
	 */
	std::array<double, 3> rotateinv(const std::array<double, 3>& d) const;

	/**
	 * apply the inverse of the rotation represented by this quaternion to d and store the result in d
	 * @param[in,out] d the vector to be rotated, on return the rotated vector
	 * @note the quaternion has to be normalized, otherwise the result is scaled by magnitude2()
	 */
	void rotateinvInPlace(std::array<double, 3>& d) const {
		std::array<double, 3> dcopy = d;
		d = rotateinv(dcopy);
	}

	/**
	 * calculate the time derivative of this quaternion: \f$ \dot{q} = \frac{1}{2} q \omega \f$
	 * @param[in]  w    angular velocity \f$ \omega \f$ in the rotating coordinate system
	 * @param[out] dqdt time derivative \f$ \dot{q} \f$
	 */
	void differentiate(const std::array<double, 3>& w, Quaternion& dqdt) const;

	/**
	 * calculate the matrix of the rotation represented by this quaternion:
	 * \f$ R d \f$ equals rotate(d) for a column vector d
	 * @param[out] R rotation matrix, stored as R[row][column]
	 * @note the quaternion has to be normalized, otherwise the matrix is scaled by magnitude2()
	 */
	void getRotMatrix(double R[3][3]) const;

	/**
	 * calculate the matrix of the inverse rotation, i.e. the transposed matrix of getRotMatrix():
	 * \f$ R d \f$ equals rotateinv(d) for a column vector d
	 * @param[out] R matrix of the inverse rotation, stored as R[row][column]
	 * @note the quaternion has to be normalized, otherwise the matrix is scaled by magnitude2()
	 */
	void getRotinvMatrix(double R[3][3]) const;

	/** @return true if the magnitude is one within the rounding errors of normalize(), false otherwise */
	bool isNormalized() const {
		// The rounding errors of normalize() and magnitude2() add up to at most 7 epsilon.
		constexpr double tolerance = 8. * std::numeric_limits<double>::epsilon();
		return std::fabs(magnitude2() - 1.) <= tolerance;
	}

	/** @return true if all components are finite, false if any component is NaN or infinite */
	bool isFinite() const {
		return std::isfinite(m_qw) && std::isfinite(m_qx) && std::isfinite(m_qy) && std::isfinite(m_qz);
	}

private:
	double m_qw, m_qx, m_qy, m_qz; // components
};

/**
 * add two quaternions
 * @param[in] a first summand
 * @param[in] b second summand
 * @return the sum \f$ a + b \f$
 */
inline Quaternion operator+(Quaternion a, const Quaternion& b) {
	a += b;
	return a;
}

/**
 * multiply two quaternions
 * @param[in] a left factor
 * @param[in] b right factor
 * @return the product \f$ a \cdot b \f$, which represents the rotation b followed by the rotation a
 */
inline Quaternion operator*(Quaternion a, const Quaternion& b) {
	a *= b;
	return a;
}

/**
 * multiply all components of a quaternion by a number
 * @param[in] q the quaternion
 * @param[in] s the factor
 * @return the product \f$ q \cdot s \f$
 */
inline Quaternion operator*(Quaternion q, double s) {
	q *= s;
	return q;
}

/**
 * multiply all components of a quaternion by a number
 * @param[in] s the factor
 * @param[in] q the quaternion
 * @return the product \f$ s \cdot q \f$
 */
inline Quaternion operator*(double s, Quaternion q) {
	q *= s;
	return q;
}

/**
 * divide all components of a quaternion by a number
 * @param[in] q the quaternion
 * @param[in] s the divisor, must not be zero
 * @return the quotient \f$ q / s \f$
 */
inline Quaternion operator/(Quaternion q, double s) {
	q /= s;
	return q;
}

#endif /*QUATERNION_H_*/

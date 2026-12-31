#ifndef FULLMOLECULE_H_
#define FULLMOLECULE_H_

#include "MoleculeInterface.h"
#include "molecules/Comp2Param.h"
#include "molecules/Site.h"

#include <array>
#include <vector>
#include <iostream>
#include "utils/mardyn_assert.h"
#include <string>


class Domain;
class CellDataSoA;

//! @brief FullMolecule modeled as LJ sphere with point polarities
class FullMolecule final : public MoleculeInterface {

public:
	/** The component is optional, but the mass is only initialized once a component is set. */
	FullMolecule(unsigned long id = 0, Component *component = nullptr,
	         double rx = 0., double ry = 0., double rz = 0.,
	         double vx = 0., double vy = 0., double vz = 0.,
	         double qw = 1., double qx = 0., double qy = 0., double qz = 0.,
	         double Dx = 0., double Dy = 0., double Dz = 0.
	);
	/* The SoA usually belongs to the cell: copies refer to the same SoA and it is not deleted with the molecule. */
	FullMolecule(const FullMolecule& m) = default;
	FullMolecule& operator=(const FullMolecule& m) = default;
	~FullMolecule() override = default;

	/** get molecule ID */
	unsigned long getID() const override { return _id; }
	/** set molecule ID */
	void setid(unsigned long id) override { _id = id; }
	/** set the molecule's component */
	void setComponent(Component *component) override { _component = component; updateMassInertia(); }
	/** return pointer to component to which the molecule belongs */
	Component* component() const override { return _component; }
	/** get component lookUpID */
	unsigned getComponentLookUpID() const override { return _component->getLookUpId();}
	/** get position coordinate */
	double r(unsigned short d) const override { return _r[d]; }
	/** set position coordinate */
	void setr(unsigned short d, double r) override { _r[d] = r; }
	/** get velocity coordinate */
	double v(unsigned short d) const override { return _v[d]; }
	/** set velocity */
	void setv(unsigned short d, double v) override { _v[d] = v; }
	/** get molecule's mass */
	double mass() const override { return _m; }

	void setF(unsigned short d, double F) override { _F[d] = F; }
	/** get coordinate of current force onto molecule */
	double F(unsigned short d) const override {return _F[d]; }

	/** get molecule's orientation
	 *
	 * The orientation is the rotation from the coordinate system of the molecule to the one of the simulation box:
	 * q().rotate() transforms a vector from the molecule to the box system, e.g. the site positions of the component,
	 * q().rotateinv() transforms from the box to the molecule system.
	 * The angular momentum D() and the torque M() are given in the box system, the moments of inertia getI() in the
	 * molecule system.
	 */
	const Quaternion& q() const override { return _q; }


	/** set molecule's orientation */
	void setq(Quaternion q) override{ _q = q; }

	/** get coordinate of the angular momentum */
	double D(unsigned short d) const override { return _L[d]; }

	/** get coordinate of the current torque onto molecule */
	double M(unsigned short d) const override { return _M[d]; }

	/** get the virial **/
	double Vi(unsigned short d) const override { return _Vi[d];}

	void setD(unsigned short d, double D) override { this->_L[d] = D; }

	inline void move(int d, double dr) override { _r[d] += dr; }

	/** get the moment of inertia of a particle */
	double getI(unsigned short d) const override { return _I[d]; }

	/** calculate and return the square velocity */
	double v2() const override {return _v[0]*_v[0]+_v[1]*_v[1]+_v[2]*_v[2]; }

	/** calculate and return the square angular momentum */
	double L2() const override {return _L[0]*_L[0]+_L[1]*_L[1]+_L[2]*_L[2]; }

	/** calculate and return the square force */
	double F2() const override {return _F[0]*_F[0]+_F[1]*_F[1]+_F[2]*_F[2]; }

	/** calculate and return the square torque */
	double M2() const override {return _M[0]*_M[0]+_M[1]*_M[1]+_M[2]*_M[2]; }

	/** return the translational energy of the molecule */
	double U_trans() const override { return 0.5 * _m * v2(); }
	double U_trans_2() const override { return _m * v2(); }
	/** return the rotational energy of the molecule */
	double U_rot() const override;
	double U_rot_2() const override { return 2. * U_rot(); }
	/** return total kinetic energy of the molecule */
	double U_kin() const override { return U_trans() + U_rot(); }

	void setupSoACache(CellDataSoABase * s, unsigned iLJ, unsigned iC, unsigned iD, unsigned iQ) override;

	void setSoA(CellDataSoABase * s) override;

	/** get number of sites */
	unsigned int numSites() const override { return _component->numSites(); }
	unsigned int numLJcenters() const override { return _component->numLJcenters(); }
	unsigned int numCharges() const override { return _component->numCharges(); }
	unsigned int numDipoles() const override { return _component->numDipoles(); }
	unsigned int numQuadrupoles() const override { return _component->numQuadrupoles(); }


	std::array<double, 3> ljcenter_d(unsigned int i) const override {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->ljcenter(i).r());
	}
	std::array<double, 3> charge_d(unsigned int i) const override {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->charge(i).r());
	}
	std::array<double, 3> dipole_d(unsigned int i) const override {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->dipole(i).r());
	}
	std::array<double, 3> quadrupole_d(unsigned int i) const override {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->quadrupole(i).r());
	}

	std::array<double, 3> site_d_abs(unsigned int i) const override {
		const unsigned n1 = numLJcenters(), n2 = numCharges()+ n1, n3 = numDipoles() + n2;
#ifndef NDEBUG
		const unsigned n4 = numQuadrupoles() + n3;
#endif
		if(i < n1) {
			return ljcenter_d_abs(i);
		} else if (i < n2) {
			return charge_d_abs(i - n1);
		} else if (i < n3) {
			return dipole_d_abs(i - n2);
		} else { mardyn_assert(i < n4);
			return quadrupole_d_abs(i - n3);
		}
	}
	std::array<double, 3> ljcenter_d_abs(unsigned int i) const override;
	std::array<double, 3> charge_d_abs(unsigned int i) const override;
	std::array<double, 3> dipole_d_abs(unsigned int i) const override;
	std::array<double, 3> quadrupole_d_abs(unsigned int i) const override;

	std::array<double, 3> dipole_e(unsigned int i) const override;
	std::array<double, 3> quadrupole_e(unsigned int i) const override;

	std::array<double, 3> site_F(unsigned int i) const override {
		const unsigned n1 = numLJcenters(), n2 = numCharges()+ n1, n3 = numDipoles() + n2;
#ifndef NDEBUG
		const unsigned n4 = numQuadrupoles() + n3;
#endif
		if(i < n1) {
			return ljcenter_F(i);
		} else if (i < n2) {
			return charge_F(i - n1);
		} else if (i < n3) {
			return dipole_F(i - n2);
		} else { mardyn_assert(i < n4);
			return quadrupole_F(i - n3);
		}
	}

	/** Calculate the difference vector and return the square (euclidean) distance.
	 *
	 * Hides MoleculeInterface::dist2() to avoid its virtual function calls for each pair of molecules.
	 * @param[in]  molecule2 molecule to which the distance shall be calculated
	 * @param[out] dr        distance vector to molecule2
	 */
	double dist2(const FullMolecule& molecule2, double dr[3]) const {
		double d2 = 0.;
		for (unsigned short d = 0; d < 3; d++) {
			dr[d] = molecule2._r[d] - _r[d];
			d2 += dr[d] * dr[d];
		}
		return d2;
	}

	/** set force acting on molecule
	 * @param F force vector (x,y,z)
	 */
	void setF(double F[3]) override { for(int d = 0; d < 3; d++ ) { _F[d] = F[d]; } }

	/** set torque acting on molecule
	 * @param M torque vector (x,y,z)
	 */
	void setM(double M[3]) override { for(int d = 0; d < 3; d++ ) { _M[d] = M[d]; } }
	void setVi(double Vi[3]) override { for(int d = 0; d < 3; d++) { _Vi[d] = Vi[d]; } }

	void Fadd(const double a[]) override { for(unsigned short d=0;d<3;++d) _F[d]+=a[d]; }
	void Madd(const double a[]) override { for(unsigned short d=0;d<3;++d) _M[d]+=a[d]; }
	void Viadd(const double a[]) override { for(unsigned short d=0;d<3;++d) _Vi[d]+=a[d]; }
	void vadd(const double ax, const double ay, const double az) override {
		_v[0] += ax; _v[1] += ay; _v[2] += az;
	}
	void vsub(const double ax, const double ay, const double az) override {
		_v[0] -= ax; _v[1] -= ay; _v[2] -= az;
	}

	void Fljcenteradd(unsigned int i, double a[]) override;
	void Fljcentersub(unsigned int i, double a[]) override;
	void Fchargeadd(unsigned int i, double a[]) override;
	void Fchargesub(unsigned int i, double a[]) override;
	void Fdipoleadd(unsigned int i, double a[]) override;
	void Fdipolesub(unsigned int i, double a[]) override;
	void Fquadrupoleadd(unsigned int i, double a[]) override;
	void Fquadrupolesub(unsigned int i, double a[]) override;

	/** First step of the leap frog integrator */
	void upd_preF(double dt) override;
	/** second step of the leap frog integrator */
	void upd_postF(double dt_halve, double& summv2, double& sumIw2) override;

	/** @brief Calculate twice the translational and rotational kinetic energies
	 * @param[out] summv2   twice the translational kinetic energy \f$ m v^2 \f$
	 * @param[out] sumIw2   twice the rotational kinetic energy \f$ I \omega^2 \f$
	 */
	void calculate_mv2_Iw2(double& summv2, double& sumIw2) override;
	void calculate_mv2_Iw2(double& summv2, double& sumIw2, double offx, double offy, double offz) override;

	/**
	 * @return format of the function write(...)
	 */
	static std::string getWriteFormat();

	/** write information to stream */
	void write(std::ostream& ostrm) const override;

	/** write binary information to stream */
	void writeBinary(std::ostream& ostrm) const override;

	/** clear forces and moments */
	void clearFM() override;
	/** calculate forces and moments for already given site forces */
	void calcFM() override;

	/** perform data consistency check for the molecule (only debug mode) */
	void check(unsigned long id) override;

	void buildOwnSoA() override;
	void releaseOwnSoA() override;

private:
	/** update mass and moment of inertia by component definition */
	void updateMassInertia() {
		if (_component != nullptr) {
			_m = _component->m();
			_I[0] = _component->I11();
			_I[1] = _component->I22();
			_I[2] = _component->I33();
			for (unsigned short d = 0; d < 3; ++d) {
				if (_I[d] != 0.)
					_invI[d] = 1. / _I[d];
				else
					_invI[d] = 0.;
			}
		}
	}

	/** get the force acting on a single site from the SoA */
	std::array<double, 3> ljcenter_F(unsigned int i) const;
	std::array<double, 3> charge_F(unsigned int i) const;
	std::array<double, 3> dipole_F(unsigned int i) const;
	std::array<double, 3> quadrupole_F(unsigned int i) const;

	/** compute the orientation of a site from the orientation of the molecule */
	std::array<double, 3> computeDipole_e(unsigned int i) const {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->dipole(i).e());
	}
	std::array<double, 3> computeQuadrupole_e(unsigned int i) const {
		mardyn_assert(_q.isNormalized());
		return _q.rotate(_component->quadrupole(i).e());
	}

	/** calculate forces and moments for already given site forces, for this precise site */
	void calcFM_site(const std::array<double, 3>& d, const std::array<double, 3>& F);

    Component *_component;  /**< component to which the molecule belongs */
	std::array<double, 3> _r;  /**< position coordinates */
	std::array<double, 3> _F;  /**< forces */
	std::array<double, 3> _v;  /**< velocity */
	Quaternion _q; /**< angular orientation */
	std::array<double, 3> _M;  /**< torque */
	std::array<double, 3> _L;  /**< angular momentum */
	std::array<double, 3> _Vi; /**< virial */
    unsigned long _id;  /**< molecule ID */

	double _m; /**< total mass */
	std::array<double, 3> _I = {0., 0.,0.};  /**< principal moments of inertia */
	std::array<double, 3> _invI = {0.,0.,0.};  /**< inverse of the moments of inertia, 0 if the moment is 0 */

	/* SoA with the absolute positions and forces of the sites and the index of the first site of each type */
	CellDataSoA * _soa;
	unsigned _soa_index_lj;
	unsigned _soa_index_c;
	unsigned _soa_index_d;
	unsigned _soa_index_q;

};

std::ostream& operator<<( std::ostream& os, const FullMolecule& m );

#endif /* FULLMOLECULE_H_ */

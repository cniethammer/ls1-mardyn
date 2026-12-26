/** @file ComponentTest.cpp
 * @brief Catch2 unit tests for the components (molecule types).
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "molecules/Component.h"
#include "utils/xmlfileUnits.h"

using Catch::Matchers::WithinRel;

TEST_CASE("Component with all site types is read from XML") {
	// Reading the parameters of the sites is covered by the SiteTest.
	XMLfileUnits config;
	config.initstring(R"(
		<moleculetype id="3" name="testcomponent">
			<site type="LJ126" id="1"> <mass>1.5</mass> <sigma>1</sigma> <epsilon>1.25</epsilon> </site>
			<site type="Charge" id="2"> <mass>0.5</mass> <charge>-0.75</charge> </site>
			<site type="Dipole" id="3">
				<dipolemoment> <x>0</x> <y>0</y> <z>1</z> <abs>2.5</abs> </dipolemoment>
			</site>
			<site type="Quadrupole" id="4">
				<quadrupolemoment> <x>0</x> <y>0</y> <z>1</z> <abs>3.5</abs> </quadrupolemoment>
			</site>
			<site type="LJ126" id="5"> <mass>2</mass> <sigma>1</sigma> <epsilon>1.75</epsilon> </site>
		</moleculetype>)");
	config.changecurrentnode("/moleculetype");

	Component component;
	component.readXML(config);

	// ID() is the index of the component and starts with 0, the id in the XML file starts with 1
	CHECK(component.ID() == 2);
	CHECK(component.getName() == "testcomponent");
	CHECK(component.numSites() == 5);
	REQUIRE(component.numLJcenters() == 2);
	REQUIRE(component.numCharges() == 1);
	REQUIRE(component.numDipoles() == 1);
	REQUIRE(component.numQuadrupoles() == 1);
	CHECK(component.ljcenter(0).eps() == 1.25);
	CHECK(component.ljcenter(1).eps() == 1.75);
	CHECK(component.charge(0).q() == -0.75);
	CHECK(component.dipole(0).abs() == 2.5);
	CHECK(component.quadrupole(0).abs() == 3.5);
	CHECK(component.m() == 4.);
}

TEST_CASE("Mass, moments of inertia and rotational degrees of freedom are calculated from the sites") {
	// The sites are given in the principal axes system with the center of mass in the origin:
	// I11 = sum m * (y^2 + z^2), I22 = sum m * (x^2 + z^2), I33 = sum m * (x^2 + y^2)
	Component component;

	SECTION("single center") {
		component.addLJcenter(0., 0., 0., 2., 1., 1.);

		CHECK(component.m() == 2.);
		CHECK(component.I11() == 0.);
		CHECK(component.I22() == 0.);
		CHECK(component.I33() == 0.);
		CHECK(component.getRotationalDegreesOfFreedom() == 0);
	}

	SECTION("linear molecule") {
		component.addLJcenter(-1.5, 0., 0., 2., 1., 1.);
		component.addLJcenter(1., 0., 0., 3., 1., 1.);

		CHECK(component.m() == 5.);
		CHECK(component.I11() == 0.);
		CHECK(component.I22() == 7.5);
		CHECK(component.I33() == 7.5);
		CHECK(component.getRotationalDegreesOfFreedom() == 2);
	}

	SECTION("non-linear molecule of LJ centers and charges") {
		component.addLJcenter(0., 0., 1., 4., 1., 1.);
		component.addCharge(3., 0., -2., 1., 0.5);
		component.addCharge(-3., 0., -2., 1., 0.5);

		CHECK(component.m() == 6.);
		CHECK(component.I11() == 12.);
		CHECK(component.I22() == 30.);
		CHECK(component.I33() == 18.);
		CHECK(component.getRotationalDegreesOfFreedom() == 3);
	}
}

TEST_CASE("Component has an orientation unless it consists of LJ centers and charges in the center of mass") {
	Component component;
	component.addLJcenter(0., 0., 0., 1., 1., 1.);
	component.addCharge(0., 0., 0., 1., 0.5);
	REQUIRE_FALSE(component.hasOrientation());

	// The added sites have no mass, so that each section checks only one reason for having an orientation.
	SECTION("moment of inertia") {
		component.setI33(1.);
		CHECK(component.hasOrientation());
	}

	SECTION("LJ center outside of the center of mass") {
		component.addLJcenter(0., 1., 0., 0., 1., 1.);
		CHECK(component.hasOrientation());
	}

	SECTION("charge outside of the center of mass") {
		component.addCharge(0., 0., 1., 0., 0.5);
		CHECK(component.hasOrientation());
	}

	SECTION("dipole") {
		component.addDipole(0., 0., 0., 0., 0., 1., 1.);
		CHECK(component.hasOrientation());
	}

	SECTION("quadrupole") {
		component.addQuadrupole(0., 0., 0., 0., 0., 1., 1.);
		CHECK(component.hasOrientation());
	}
}

TEST_CASE("LJ potential is shifted only for the LJ centers requesting it") {
	XMLfileUnits config;
	config.initstring(R"(
		<moleculetype id="1" name="testcomponent">
			<site type="LJ126" id="1">
				<mass>1</mass> <sigma>2</sigma> <epsilon>0.5</epsilon> <shifted>true</shifted>
			</site>
			<site type="LJ126" id="2">
				<mass>1</mass> <sigma>2</sigma> <epsilon>0.5</epsilon> <shifted>false</shifted>
			</site>
		</moleculetype>)");
	config.changecurrentnode("/moleculetype");

	Component component;
	component.readXML(config);
	component.updateAllLJcentersShift(4.);

	// 24 * epsilon * ((sigma / rc)^6 - (sigma / rc)^12) = 24 * 0.5 * (1 / 64 - 1 / 4096)
	REQUIRE(component.numLJcenters() == 2);
	CHECK_THAT(component.ljcenter(0).shift6(), WithinRel(0.1845703125, 1e-14));
	CHECK(component.ljcenter(1).shift6() == 0.);
}

TEST_CASE("Moments of inertia given in XML determine the rotational degrees of freedom") {
	XMLfileUnits config;
	Component component;

	SECTION("single center with a dipole") {
		config.initstring(R"(
			<moleculetype id="1" name="testcomponent">
				<site type="LJ126" id="1"> <mass>1</mass> <sigma>1</sigma> <epsilon>1</epsilon> </site>
				<site type="Dipole" id="2">
					<dipolemoment> <x>0</x> <y>0</y> <z>1</z> </dipolemoment>
				</site>
				<momentsofinertia> <Ixx>1.5</Ixx> <Iyy>2.5</Iyy> <Izz>0</Izz> </momentsofinertia>
			</moleculetype>)");
		config.changecurrentnode("/moleculetype");
		component.readXML(config);

		CHECK(component.I11() == 1.5);
		CHECK(component.I22() == 2.5);
		CHECK(component.I33() == 0.);
		CHECK(component.getRotationalDegreesOfFreedom() == 2);
	}

	SECTION("rotation disabled for a linear molecule") {
		config.initstring(R"(
			<moleculetype id="1" name="testcomponent">
				<site type="LJ126" id="1">
					<coords> <x>0</x> <y>0</y> <z>-1</z> </coords>
					<mass>1</mass> <sigma>1</sigma> <epsilon>1</epsilon>
				</site>
				<site type="LJ126" id="2">
					<coords> <x>0</x> <y>0</y> <z>1</z> </coords>
					<mass>1</mass> <sigma>1</sigma> <epsilon>1</epsilon>
				</site>
				<momentsofinertia> <Ixx>0</Ixx> <Iyy>0</Iyy> <Izz>0</Izz> </momentsofinertia>
			</moleculetype>)");
		config.changecurrentnode("/moleculetype");
		component.readXML(config);

		CHECK(component.I11() == 0.);
		CHECK(component.I22() == 0.);
		CHECK(component.I33() == 0.);
		CHECK(component.getRotationalDegreesOfFreedom() == 0);
	}
}

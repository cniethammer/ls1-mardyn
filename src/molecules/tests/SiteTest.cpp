/** @file SiteTest.cpp
 * @brief Catch2 unit tests for reading the interaction sites from XML.
 */

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cmath>

#include "molecules/Site.h"
#include "utils/xmlfileUnits.h"

using Catch::Matchers::WithinAbs;

TEST_CASE("LJcenter is read from XML") {
	XMLfileUnits config;
	LJcenter site;

	SECTION("all parameters") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<coords> <x>1.5</x> <y>-2.5</y> <z>3.5</z> </coords>
				<mass>12.5</mass>
				<sigma>2.25</sigma>
				<epsilon>0.75</epsilon>
				<shifted>true</shifted>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK(site.getName() == "testsite");
		CHECK(site.rx() == 1.5);
		CHECK(site.ry() == -2.5);
		CHECK(site.rz() == 3.5);
		CHECK(site.m() == 12.5);
		CHECK(site.sigma() == 2.25);
		CHECK(site.eps() == 0.75);
		CHECK(site.shiftRequested());
		// the shift depends on the cutoff radius, so it is not calculated when reading the site
		CHECK(site.shift6() == 0.);
	}

	SECTION("not shifted by default") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<mass>12.5</mass>
				<sigma>2.25</sigma>
				<epsilon>0.75</epsilon>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_FALSE(site.shiftRequested());
	}
}

TEST_CASE("Charge is read from XML") {
	XMLfileUnits config;
	config.initstring(R"(
		<site id="1" name="testsite">
			<mass>1.5</mass>
			<charge>-0.75</charge>
		</site>)");
	config.changecurrentnode("/site");

	Charge site;
	site.readXML(config);

	CHECK(site.m() == 1.5);
	CHECK(site.q() == -0.75);
}

TEST_CASE("Dipole is read from XML") {
	constexpr double tolerance = 1e-14;
	XMLfileUnits config;
	Dipole site;

	SECTION("vector is normalized and its length is the strength") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<dipolemoment>
					<x>12</x> <y>-15</y> <z>16</z>
				</dipolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.48, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(-0.6, tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.64, tolerance));
		CHECK_THAT(site.abs(), WithinAbs(25., tolerance));
	}

	SECTION("explicit strength has priority over the length of the vector") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<dipolemoment>
					<x>12</x> <y>-15</y> <z>16</z>
					<abs>2.5</abs>
				</dipolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.48, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(-0.6, tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.64, tolerance));
		CHECK(site.abs() == 2.5);
	}

	SECTION("polar angles in degrees") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<dipolemoment>
					<theta>60</theta> <phi>30</phi>
					<abs>2.5</abs>
				</dipolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.75, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(std::sqrt(3.) / 4., tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.5, tolerance));
		CHECK(site.abs() == 2.5);
	}
}

TEST_CASE("Quadrupole is read from XML") {
	constexpr double tolerance = 1e-14;
	XMLfileUnits config;
	Quadrupole site;

	SECTION("vector is normalized and its length is the strength") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<quadrupolemoment>
					<x>12</x> <y>-15</y> <z>16</z>
				</quadrupolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.48, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(-0.6, tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.64, tolerance));
		CHECK_THAT(site.abs(), WithinAbs(25., tolerance));
	}

	SECTION("explicit strength has priority over the length of the vector") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<quadrupolemoment>
					<x>12</x> <y>-15</y> <z>16</z>
					<abs>2.5</abs>
				</quadrupolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.48, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(-0.6, tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.64, tolerance));
		CHECK(site.abs() == 2.5);
	}

	SECTION("polar angles in degrees") {
		config.initstring(R"(
			<site id="1" name="testsite">
				<quadrupolemoment>
					<theta>60</theta> <phi>30</phi>
					<abs>2.5</abs>
				</quadrupolemoment>
			</site>)");
		config.changecurrentnode("/site");
		site.readXML(config);

		CHECK_THAT(site.ex(), WithinAbs(0.75, tolerance));
		CHECK_THAT(site.ey(), WithinAbs(std::sqrt(3.) / 4., tolerance));
		CHECK_THAT(site.ez(), WithinAbs(0.5, tolerance));
		CHECK(site.abs() == 2.5);
	}
}

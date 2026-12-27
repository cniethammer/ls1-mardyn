/*
 * Adios2IOTest.cpp
 *
 * Check whether an ADIOS2 checkpoint can be successfully written and read again.
 */

#include "io/adios2/tests/Adios2IOTest.h"

#include <random>
#include <string>

#include "Domain.h"
#include "Simulation.h"
#include "ensemble/EnsembleBase.h"
#include "io/adios2/Adios2Reader.h"
#include "io/adios2/Adios2Writer.h"
#include "molecules/Molecule.h"
#include "molecules/Quaternion.h"
#include "parallel/DomainDecompBase.h"
#include "particleContainer/ParticleContainer.h"
#include "utils/xmlfileUnits.h"
#ifdef MARDYN_AUTOPAS
#include "particleContainer/AutoPasContainer.h"
#else
#include "particleContainer/LinkedCells.h"
#endif

TEST_SUITE_REGISTRATION(Adios2IOTest);

Molecule Adios2IOTest::createMolecule(unsigned long id, Component& component) {
	std::mt19937 rnd(id);
	std::uniform_real_distribution<double> position(0., BOX_LENGTH);
	std::uniform_real_distribution<double> velocity(-1., 1.);

	// separate statements, as the evaluation order of function arguments is unspecified
	const double rx = position(rnd);
	const double ry = position(rnd);
	const double rz = position(rnd);
	const double vx = velocity(rnd);
	const double vy = velocity(rnd);
	const double vz = velocity(rnd);
	Molecule molecule(id, &component, rx, ry, rz, vx, vy, vz);

	if (component.hasOrientation()) {
		std::uniform_real_distribution<double> orientation(-1., 1.);
		const double qw = orientation(rnd);
		const double qx = orientation(rnd);
		const double qy = orientation(rnd);
		const double qz = orientation(rnd);
		Quaternion q(qw, qx, qy, qz);
		q.normalize();
		molecule.setq(q);

		std::uniform_real_distribution<double> angularMomentum(-1., 1.);
		for (int d = 0; d < 3; ++d) {
			molecule.setD(d, angularMomentum(rnd));
		}
	}
	return molecule;
}

Component& Adios2IOTest::addComponent(const std::string& name) {
	// Adios2Writer and Adios2Reader use the components of the ensemble
	Component& component = _simulation.getEnsemble()->getComponents()->emplace_back();
	component.setName(name);
	return component;
}

std::unique_ptr<ParticleContainer> Adios2IOTest::createContainer() {
	double boxMin[3];
	double boxMax[3];
	_domainDecomposition->getBoundingBoxMinMax(_domain, boxMin, boxMax);
#ifdef MARDYN_AUTOPAS
	auto container = std::make_unique<AutoPasContainer>(CUTOFF);
	container->rebuild(boxMin, boxMax);
	return container;
#else
	return std::make_unique<LinkedCells>(boxMin, boxMax, CUTOFF);
#endif
}

std::unique_ptr<ParticleContainer> Adios2IOTest::createFilledContainer(Component& component,
                                                                       unsigned long numParticles) {
	auto container = createContainer();
	for (unsigned long id = 0; id < numParticles; ++id) {
		Molecule molecule = createMolecule(id, component);
		// addParticle() would also accept molecules in the halo region
		if (container->isInBoundingBox(molecule.r_arr().data())) {
			container->addParticle(molecule);
		}
	}
	return container;
}

void Adios2IOTest::testSingleCenter() {
	Component& component = addComponent("1CLJ");
	component.addLJcenter(0, 0, 0, 1, 1, 1);
	ASSERT_TRUE(!component.hasOrientation());
	checkRoundTrip(component, "rootOnly", 100);
}

void Adios2IOTest::testMultiCenter() {
	Component& component = addComponent("1CLJ1D1Q");
	component.addLJcenter(0, 0, 0, 1, 1, 1);
	component.addDipole(0, 0, -0.5, 0, 0, 1, 1);
	component.addQuadrupole(0, 0, 0.5, 0, 0, 1, 1);
	ASSERT_TRUE(component.hasOrientation());
	checkRoundTrip(component, "rootOnly", 100);
}

void Adios2IOTest::testParallelRead() {
	Component& component = addComponent("1CLJ");
	component.addLJcenter(0, 0, 0, 1, 1, 1);
	checkRoundTrip(component, "parallelRead", 100);
	// 4 processes: 2 molecules per process and a remainder of 3
	checkRoundTrip(component, "parallelRead", 11);
	// 4 processes: some of them read no molecules
	checkRoundTrip(component, "parallelRead", 2);
}

void Adios2IOTest::checkRoundTrip(Component& component, const std::string& readMode, unsigned long numParticles) {
	for (int d = 0; d < 3; ++d) {
		_domain->setGlobalLength(d, BOX_LENGTH);
	}

	const std::string filename = "adios2restart.bp";

	// Write the checkpoint in its own scope, so that the writer and the original molecules are gone
	// before reading and only the file is left.
	{
		auto container = createFilledContainer(component, numParticles);
		XMLfileUnits config;
		config.initstring(("<writer><outputfile>" + filename + "</outputfile></writer>").c_str());
		config.changecurrentnode("/writer");

		Adios2Writer writer;
		writer.readXML(config);
		writer.init(container.get(), _domainDecomposition, _domain);
		writer.endStep(container.get(), _domainDecomposition, _domain, 0);
		writer.finish(container.get(), _domainDecomposition, _domain);
	}

	// Read the checkpoint into an empty container.
	auto container = createContainer();
	XMLfileUnits config;
	config.initstring(("<reader><filename>" + filename + "</filename><mode>" + readMode + "</mode></reader>").c_str());
	config.changecurrentnode("/reader");

	Adios2Reader reader;
	reader.readXML(config);
	const unsigned long numParticlesInFile = reader.readPhaseSpace(container.get(), _domain, _domainDecomposition);
	ASSERT_EQUAL(numParticles, numParticlesInFile);

	// Every molecule has to be on exactly one process. assertDisjunctivity() alone does not check this:
	// it only detects duplicate ids, but no missing molecules, and does nothing in builds without MPI.
	// So check the total number of molecules, too. Only in builds without MPI, the same number of lost
	// and duplicated molecules would remain undetected.
	ASSERT_EQUAL(numParticles, _domain->getglobalNumMolecules(true, container.get(), _domainDecomposition));
	_domainDecomposition->assertDisjunctivity(container.get());

	// Adios2Writer may store floating point data in lower precision than the molecules do, so
	// expect the original values rounded to the precision of the file.
	auto asStored = [](double value) { return static_cast<double>(static_cast<Adios2Writer::PRECISION>(value)); };

	for (auto it = container->iterator(ParticleIterator::ONLY_INNER_AND_BOUNDARY); it.isValid(); ++it) {
		const unsigned long id = it->getID();
		ASSERT_TRUE_MSG("unknown molecule id", id < numParticles);

		const Molecule expected = createMolecule(id, component);
		for (int d = 0; d < 3; ++d) {
			ASSERT_EQUAL(asStored(expected.r(d)), it->r(d));
			ASSERT_EQUAL(asStored(expected.v(d)), it->v(d));
			ASSERT_EQUAL(asStored(expected.D(d)), it->D(d));
		}
		ASSERT_EQUAL(asStored(expected.q().qw()), it->q().qw());
		ASSERT_EQUAL(asStored(expected.q().qx()), it->q().qx());
		ASSERT_EQUAL(asStored(expected.q().qy()), it->q().qy());
		ASSERT_EQUAL(asStored(expected.q().qz()), it->q().qz());
	}
}

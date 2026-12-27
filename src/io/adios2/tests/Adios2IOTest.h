/*
 * Adios2IOTest.h
 *
 * Check whether an ADIOS2 checkpoint can be successfully written and read again.
 */
#pragma once

#include <memory>
#include <string>

#include "molecules/Component.h"
#include "molecules/MoleculeForwardDeclaration.h"
#include "utils/TestWithSimulationSetup.h"

class ParticleContainer;

class Adios2IOTest : public utils::TestWithSimulationSetup {
	TEST_SUITE(Adios2IOTest);
	TEST_METHOD(testSingleCenter);
	TEST_METHOD(testMultiCenter);
	TEST_METHOD(testParallelRead);
	TEST_SUITE_END();

public:
	Adios2IOTest() = default;
	~Adios2IOTest() override = default;

	/** @brief Round trip of molecules with one LJ center, for which no orientation is written. */
	void testSingleCenter();

	/** @brief Round trip of molecules with an LJ center, a dipole and a quadrupole, for which the orientation
	 * has to be kept.
	 */
	void testMultiCenter();

	/** @brief Round trip with the reader mode parallelRead, also for few molecules per process and for fewer
	 * molecules than processes.
	 */
	void testParallelRead();

private:
	/** @brief Write a checkpoint with Adios2Writer, read it again with Adios2Reader and compare the molecules.
	 *
	 * @param component  component of all molecules, has to be in the ensemble
	 * @param readMode  mode of the Adios2Reader: rootOnly or parallelRead
	 * @param numParticles  total number of molecules
	 */
	void checkRoundTrip(Component& component, const std::string& readMode, unsigned long numParticles);

	/** @brief Add a component with the given name and without any sites to the ensemble. */
	static Component& addComponent(const std::string& name);

	/** @brief Create the molecule with the given id and component.
	 *
	 * Position and velocity are random, but depend only on the id. So the expected molecule for any
	 * id can be recreated on every process, without storing the molecules. The same applies to orientation
	 * and angular momentum, if they matter for the component. Otherwise, they have their default values.
	 *
	 * @param component  has to outlive the molecule, which keeps a pointer to it
	 */
	static Molecule createMolecule(unsigned long id, Component& component);

	/** @brief Create an empty particle container covering the subdomain of this process. */
	std::unique_ptr<ParticleContainer> createContainer();

	/** @brief Create a particle container with those of the numParticles molecules, which are located
	 * in the subdomain of this process.
	 *
	 * @param component  component of all molecules, has to outlive the container
	 * @param numParticles  total number of molecules
	 */
	std::unique_ptr<ParticleContainer> createFilledContainer(Component& component, unsigned long numParticles);

	static constexpr double BOX_LENGTH = 10.;
	static constexpr double CUTOFF = 2.5;
};

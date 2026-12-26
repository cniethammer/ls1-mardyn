/*
 * Adios2IOTest.h
 *
 * Check whether an ADIOS2 checkpoint can be successfully written and read again.
 */
#pragma once

#include <memory>

#include "molecules/Component.h"
#include "molecules/MoleculeForwardDeclaration.h"
#include "utils/TestWithSimulationSetup.h"

class ParticleContainer;

class Adios2IOTest : public utils::TestWithSimulationSetup {
	TEST_SUITE(Adios2IOTest);
	TEST_METHOD(testWriteAndReadCheckpoint);
	TEST_SUITE_END();

public:
	Adios2IOTest() = default;
	~Adios2IOTest() override = default;

	/** @brief Write a checkpoint with Adios2Writer and read it again with Adios2Reader. */
	void testWriteAndReadCheckpoint();

private:
	/** @brief Create the molecule with the given id and component.
	 *
	 * Position and velocity are random, but depend only on the id. So the expected molecule for any
	 * id can be recreated on every process, without storing the molecules.
	 *
	 * @param component  has to outlive the molecule, which keeps a pointer to it
	 */
	static Molecule createMolecule(unsigned long id, Component& component);

	/** @brief Create an empty particle container covering the subdomain of this process. */
	std::unique_ptr<ParticleContainer> createContainer();

	/** @brief Create a particle container with those of the NUM_PARTICLES molecules, which are located
	 * in the subdomain of this process.
	 *
	 * @param component  component of all molecules, has to outlive the container
	 */
	std::unique_ptr<ParticleContainer> createFilledContainer(Component& component);

	static constexpr unsigned long NUM_PARTICLES = 100;
	static constexpr double BOX_LENGTH = 10.;
	static constexpr double CUTOFF = 2.5;
};

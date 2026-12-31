#ifndef SRC_MOLECULES_MOLECULE_H_
#define SRC_MOLECULES_MOLECULE_H_

/* The class used as Molecule is selected at compile time. All variants implement the MoleculeInterface:
 * - MoleculeRMM: reduced memory mode (ENABLE_REDUCED_MEMORY_MODE)
 * - AutoPasSimpleMolecule: AutoPas particle container (MARDYN_AUTOPAS)
 * - FullMolecule: default
 */
#if defined(ENABLE_REDUCED_MEMORY_MODE)
	#include "MoleculeRMM.h"
	typedef MoleculeRMM Molecule;
#elif defined(MARDYN_AUTOPAS)
	#include "AutoPasSimpleMolecule.h"
	typedef AutoPasSimpleMolecule Molecule;
#else
	#include "FullMolecule.h"
	typedef FullMolecule Molecule;
#endif

#endif /* SRC_MOLECULES_MOLECULE_H_ */

/*
 * Adios2Reader.cpp
 */

#include "Adios2Reader.h"
#include "particleContainer/ParticleContainer.h"
#include "Domain.h"
#include "Simulation.h"
#include "utils/mardyn_assert.h"
#include "parallel/DomainDecompBase.h"
#ifdef ENABLE_MPI
#include "parallel/ParticleData.h"
#endif
#include "utils/xmlfile.h"

void Adios2Reader::init(ParticleContainer* particleContainer,
        DomainDecompBase* domainDecomp, Domain* domain) {
};

void Adios2Reader::readXML(XMLfileUnits& xmlconfig) {
	_mode = "rootOnly";
	xmlconfig.getNodeValue("mode", _mode);
	Log::global_log->info() << "[Adios2Reader] Input mode: " << _mode << std::endl;
	_inputfile = "mardyn.bp";
	xmlconfig.getNodeValue("filename", _inputfile);
	Log::global_log->info() << "[Adios2Reader] Inputfile: " << _inputfile << std::endl;
	_adios2enginetype = "BP4";
	xmlconfig.getNodeValue("adios2enginetype", _adios2enginetype);
	Log::global_log->info() << "[Adios2Reader] Adios2 engine type: " << _adios2enginetype << std::endl;
	_step = -1;
	xmlconfig.getNodeValue("adios2step", _step);
	Log::global_log->info() << "[Adios2Reader] step to load from input file: " << _step << std::endl;
	_bufferSize = DEFAULT_BUFFER_SIZE;
	xmlconfig.getNodeValue("buffersize", _bufferSize);
	if (_bufferSize == 0) {
		MARDYN_EXIT("[Adios2Reader] buffersize has to be larger than 0.");
	}
	Log::global_log->info() << "[Adios2Reader] Buffer size (mode rootOnly): " << _bufferSize << " bytes" << std::endl;

	if (!mainInstance) initAdios2();
};

unsigned long Adios2Reader::readPhaseSpace(ParticleContainer* particleContainer, Domain* domain,
										   DomainDecompBase* domainDecomp) {
	auto variables = io->AvailableVariables();

	auto total_steps = std::stoi(variables["simulationtime"]["AvailableStepsCount"]);
	Log::global_log->info() << "[Adios2Reader] Total Steps in adios file " << total_steps << std::endl;

	// negative values count from the end: -1 is the last step
	const int step = _step < 0 ? total_steps + _step : _step;
	if (step < 0 || step >= total_steps) {
		std::ostringstream error_message;
		error_message << "[Adios2Reader] Step " << _step << " is not available, the file contains " << total_steps
					  << " steps" << std::endl;
		MARDYN_EXIT(error_message.str());
	}
	_step = step;

	// The file contains only the ids of the components, their definitions are taken from the ensemble.
	const auto numComponentsInFile = io->InquireAttribute<int>("num_components");
	if (numComponentsInFile) {
		const int numComponents = _simulation.getEnsemble()->getComponents()->size();
		if (numComponents < numComponentsInFile.Data()[0]) {
			std::ostringstream error_message;
			error_message << "[Adios2Reader] The file was written with " << numComponentsInFile.Data()[0]
						  << " components, but only " << numComponents << " are defined in the input" << std::endl;
			MARDYN_EXIT(error_message.str());
		}
		if (numComponents > numComponentsInFile.Data()[0]) {
			Log::global_log->warning() << "[Adios2Reader] The file was written with " << numComponentsInFile.Data()[0]
									   << " components, but " << numComponents << " are defined in the input"
									   << std::endl;
		}
	}

	particle_count = std::stoi(variables["rx"]["Shape"]);
	Log::global_log->info() << "[Adios2Reader] Particle count: " << particle_count << std::endl;

	Timer inputTimer;
	inputTimer.start();

	if (_mode == "rootOnly") {
		rootOnlyRead(particleContainer, domain, domainDecomp);
#ifdef ENABLE_MPI
		MPI_Bcast(&_simtime, 1, MPI_DOUBLE, 0, domainDecomp->getCommunicator());
#endif
	} else if (_mode == "parallelRead") {
		parallelRead(particleContainer, domain, domainDecomp);
	} else {
		std::ostringstream error_message;
		error_message << "[Adios2Reader] Unknown _mode '" << _mode << "'" << std::endl;
		MARDYN_EXIT(error_message.str());
	}

	_simulation.setSimulationTime(_simtime);
	Log::global_log->info() << "[Adios2Reader] simulation time is: " << _simtime << std::endl;

	Log::global_log->info() << "[Adios2Reader] Finished reading molecules: 100%" << std::endl;
	Log::global_log->info() << "[Adios2Reader] Reading Molecules done" << std::endl;

	inputTimer.stop();
	Log::global_log->info() << "[Adios2Reader] Initial IO took: " << inputTimer.get_etime() << " sec" << std::endl;

	if (domain->getglobalRho() == 0.) {
		domain->setglobalRho(domain->getglobalNumMolecules(true, particleContainer, domainDecomp) / domain->getGlobalVolume());
		Log::global_log->info() << "[Adios2Reader] Calculated Rho_global = " << domain->getglobalRho() << std::endl;
	}

	engine->Close();
	Log::global_log->info() << "[Adios2Reader] finish." << std::endl;

	return particle_count;
};

void Adios2Reader::rootOnlyRead(ParticleContainer* particleContainer, Domain* domain,
								  DomainDecompBase* domainDecomp) {

	std::variant<std::vector<float>, std::vector<double>> rx, ry, rz, vx, vy, vz, qw, qx, qy, qz, Lx, Ly, Lz;
	std::vector<uint64_t> mol_id, comp_id;
	std::vector<Component>& components = *(_simulation.getEnsemble()->getComponents());
#ifdef ENABLE_MPI
	MPI_Datatype mpi_Particle;
	ParticleData::getMPIType(mpi_Particle);
	constexpr uint64_t bytesPerParticle = sizeof(ParticleData);
#else
	// 2 ids and 13 floating point values (3r, 3v, 4q, 3L)
	constexpr uint64_t bytesPerParticle = 2 * sizeof(uint64_t) + 13 * sizeof(double);
#endif

	// Root reads the particles in blocks and sends each block in one MPI_Bcast to all processes.
	// A block contains at least one particle, even if the buffer size is smaller than that.
	const uint64_t maxParticlesPerRead = std::max<uint64_t>(_bufferSize / bytesPerParticle, 1);
	const uint64_t num_reads = (particle_count + maxParticlesPerRead - 1) / maxParticlesPerRead;
	Log::global_log->info() << "[Adios2Reader] Input is divided into " << num_reads << " sequential reads of up to "
							<< maxParticlesPerRead << " particles." << std::endl;

	auto variables = io->AvailableVariables();

	for (const auto &var : variables) {
		if (var.first == "rx") {
			if (var.second.at("Type") != "double") {
				Log::global_log->info() << "[Adios2Reader] Detected single precision" << std::endl;
				_single_precision = true;
				rx = std::vector<float>();
				ry = std::vector<float>();
				rz = std::vector<float>();
				vx = std::vector<float>();
				vy = std::vector<float>();
				vz = std::vector<float>();
				qw = std::vector<float>();
				qx = std::vector<float>();
				qy = std::vector<float>();
				qz = std::vector<float>();
				Lx = std::vector<float>();
				Ly = std::vector<float>();
				Lz = std::vector<float>();
			} else {
				Log::global_log->info() << "[Adios2Reader] Detected double precision" << std::endl;
				rx = std::vector<double>();
				ry = std::vector<double>();
				rz = std::vector<double>();
				vx = std::vector<double>();
				vy = std::vector<double>();
				vz = std::vector<double>();
				qw = std::vector<double>();
				qx = std::vector<double>();
				qy = std::vector<double>();
				qz = std::vector<double>();
				Lx = std::vector<double>();
				Ly = std::vector<double>();
				Lz = std::vector<double>();
			}
		}
	}

	for (uint64_t read = 0; read < num_reads; read++) {
		Log::global_log->info() << "[Adios2Reader] Performing read " << read << std::endl;
		const uint64_t offset = read * maxParticlesPerRead;
		// the last block may be smaller
		const uint64_t numParticlesToRead = std::min(maxParticlesPerRead, particle_count - offset);
		if (domainDecomp->getRank() == 0) {
			if (_single_precision) {
				performInquire(variables, numParticlesToRead, offset, std::get<std::vector<float>>(rx),
							   std::get<std::vector<float>>(ry), std::get<std::vector<float>>(rz),
							   std::get<std::vector<float>>(vx), std::get<std::vector<float>>(vy),
							   std::get<std::vector<float>>(vz), std::get<std::vector<float>>(qw),
							   std::get<std::vector<float>>(qx), std::get<std::vector<float>>(qy),
							   std::get<std::vector<float>>(qz), std::get<std::vector<float>>(Lx),
							   std::get<std::vector<float>>(Ly), std::get<std::vector<float>>(Lz), mol_id, comp_id);
			} else {
				performInquire(variables, numParticlesToRead, offset, std::get<std::vector<double>>(rx),
							   std::get<std::vector<double>>(ry), std::get<std::vector<double>>(rz),
							   std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
							   std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw),
							   std::get<std::vector<double>>(qx), std::get<std::vector<double>>(qy),
							   std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
							   std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz), mol_id, comp_id);
			}
		}

		engine->PerformGets();
		Log::global_log->info() << "[Adios2Reader] Read " << read << " done." << std::endl;

#ifdef ENABLE_MPI
		std::vector<ParticleData> particle_buff(numParticlesToRead);
		if (domainDecomp->getRank() == 0) {
			for (int i = 0; i < numParticlesToRead; i++) {
				Molecule m1;
				if (_single_precision) {
					m1 = fillMolecule(i, mol_id, comp_id, std::get<std::vector<float>>(rx),
									  std::get<std::vector<float>>(ry), std::get<std::vector<float>>(rz),
									  std::get<std::vector<float>>(vx), std::get<std::vector<float>>(vy),
									  std::get<std::vector<float>>(vz), std::get<std::vector<float>>(qw),
									  std::get<std::vector<float>>(qx), std::get<std::vector<float>>(qy),
									  std::get<std::vector<float>>(qz), std::get<std::vector<float>>(Lx),
									  std::get<std::vector<float>>(Ly), std::get<std::vector<float>>(Lz));
				} else {
					m1 = fillMolecule(i, mol_id, comp_id, std::get<std::vector<double>>(rx),
									  std::get<std::vector<double>>(ry), std::get<std::vector<double>>(rz),
									  std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
									  std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw),
									  std::get<std::vector<double>>(qx), std::get<std::vector<double>>(qy),
									  std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
									  std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz));
				}
				ParticleData::MoleculeToParticleData(particle_buff[i], m1);
			}
		}
		MPI_Bcast(particle_buff.data(), numParticlesToRead, mpi_Particle, 0, domainDecomp->getCommunicator());

		for (int j = 0; j < numParticlesToRead; j++) {
			Molecule m =
				Molecule(particle_buff[j].id, &components[particle_buff[j].cid], particle_buff[j].r[0],
						 particle_buff[j].r[1], particle_buff[j].r[2], particle_buff[j].v[0], particle_buff[j].v[1],
						 particle_buff[j].v[2], particle_buff[j].q[0], particle_buff[j].q[1], particle_buff[j].q[2],
						 particle_buff[j].q[3], particle_buff[j].D[0], particle_buff[j].D[1], particle_buff[j].D[2]);

			// only add particle if it is inside of the own domain!
			if (particleContainer->isInBoundingBox(m.r_arr().data())) {
				particleContainer->addParticle(m, true, false);
			}

			components[m.componentid()].incNumMolecules();
			domain->setglobalRotDOF(components[m.componentid()].getRotationalDegreesOfFreedom() +
									domain->getglobalRotDOF());
		}
#else
		for (int i = 0; i < numParticlesToRead; i++) {
			Log::global_log->debug() << "[Adios2Reader] Processing particle " << offset + i << std::endl;
			Molecule m;
			if (_single_precision) {
				m = fillMolecule(i, mol_id, comp_id, std::get<std::vector<float>>(rx), std::get<std::vector<float>>(ry),
								 std::get<std::vector<float>>(rz), std::get<std::vector<float>>(vx),
								 std::get<std::vector<float>>(vy), std::get<std::vector<float>>(vz),
								 std::get<std::vector<float>>(qw), std::get<std::vector<float>>(qx),
								 std::get<std::vector<float>>(qy), std::get<std::vector<float>>(qz),
								 std::get<std::vector<float>>(Lx), std::get<std::vector<float>>(Ly),
								 std::get<std::vector<float>>(Lz));
			} else {
				m = fillMolecule(i, mol_id, comp_id, std::get<std::vector<double>>(rx),
								 std::get<std::vector<double>>(ry), std::get<std::vector<double>>(rz),
								 std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
								 std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw),
								 std::get<std::vector<double>>(qx), std::get<std::vector<double>>(qy),
								 std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
								 std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz));
			}

			// only add particle if it is inside of the own domain!
			if (particleContainer->isInBoundingBox(m.r_arr().data())) {
				particleContainer->addParticle(m, true, false);
			}

			components[m.componentid()].incNumMolecules();
			domain->setglobalRotDOF(components[m.componentid()].getRotationalDegreesOfFreedom() +
									domain->getglobalRotDOF());
		}
#endif

		// Print status message
		unsigned long iph = num_reads / 100;
		if (iph != 0 && (read % iph) == 0)
			Log::global_log->info() << "[Adios2Read] Finished reading molecules: " << read / iph << "%\r" << std::flush;
	}
}

void Adios2Reader::parallelRead(ParticleContainer* particleContainer, Domain* domain,
								  DomainDecompBase* domainDecomp) {

    std::variant<std::vector<float>, std::vector<double>> rx, ry, rz, vx, vy, vz, qw, qx, qy, qz, Lx, Ly, Lz;
	std::vector<uint64_t> mol_id, comp_id;
	std::vector<Component>& components = *(_simulation.getEnsemble()->getComponents());
    auto variables = io->AvailableVariables();

	for (const auto &var : variables) {
		if (var.first == "rx") {
			if (var.second.at("Type") != "double") {
				Log::global_log->info() << "[Adios2Reader] Detected single precision" << std::endl;
				_single_precision = true;
				rx = std::vector<float>();
				ry = std::vector<float>();
				rz = std::vector<float>();
				vx = std::vector<float>();
				vy = std::vector<float>();
				vz = std::vector<float>();
				qw = std::vector<float>();
				qx = std::vector<float>();
				qy = std::vector<float>();
				qz = std::vector<float>();
				Lx = std::vector<float>();
				Ly = std::vector<float>();
				Lz = std::vector<float>();
			} else {
				Log::global_log->info() << "[Adios2Reader] Detected double precision" << std::endl;
				rx = std::vector<double>();
				ry = std::vector<double>();
				rz = std::vector<double>();
				vx = std::vector<double>();
				vy = std::vector<double>();
				vz = std::vector<double>();
				qw = std::vector<double>();
				qx = std::vector<double>();
				qy = std::vector<double>();
				qz = std::vector<double>();
				Lx = std::vector<double>();
				Ly = std::vector<double>();
				Lz = std::vector<double>();
			}
		}
	}

	// Each process reads a contiguous part of the particles in the file, from its own first particle up to the
	// first one of the next process. The sizes of these parts differ by at most one.
	const uint64_t numProcs = domainDecomp->getNumProcs();
	auto firstParticleOfRank = [&](uint64_t rank) { return particle_count * rank / numProcs; };
	const uint64_t offset = firstParticleOfRank(domainDecomp->getRank());
	const uint64_t numParticlesToRead = firstParticleOfRank(domainDecomp->getRank() + 1) - offset;

	if (_single_precision) {
		performInquire(
			variables, numParticlesToRead, offset, std::get<std::vector<float>>(rx), std::get<std::vector<float>>(ry),
			std::get<std::vector<float>>(rz), std::get<std::vector<float>>(vx), std::get<std::vector<float>>(vy),
			std::get<std::vector<float>>(vz), std::get<std::vector<float>>(qw), std::get<std::vector<float>>(qx),
			std::get<std::vector<float>>(qy), std::get<std::vector<float>>(qz), std::get<std::vector<float>>(Lx),
			std::get<std::vector<float>>(Ly), std::get<std::vector<float>>(Lz), mol_id, comp_id);
	} else {
		performInquire(
			variables, numParticlesToRead, offset, std::get<std::vector<double>>(rx), std::get<std::vector<double>>(ry),
			std::get<std::vector<double>>(rz), std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
			std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw), std::get<std::vector<double>>(qx),
			std::get<std::vector<double>>(qy), std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
			std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz), mol_id, comp_id);
	}

    engine->PerformGets();
	Log::global_log->debug() << "[Adios2Reader] Processed gets." << std::endl;

#ifdef ENABLE_MPI
	MPI_Datatype mpi_Particle;
	ParticleData::getMPIType(mpi_Particle);

	std::vector<int> counts_array(numProcs);
	std::vector<int> displacements_array(numProcs);
	for (uint64_t rank = 0; rank < numProcs; ++rank) {
		displacements_array[rank] = firstParticleOfRank(rank);
		counts_array[rank] = firstParticleOfRank(rank + 1) - firstParticleOfRank(rank);
	}
#endif

#ifdef ENABLE_MPI
	std::vector<ParticleData> particle_buff(particle_count);
	for (int i = 0; i < numParticlesToRead; i++) {
    	Molecule m1;
		if (_single_precision) {
			m1 = fillMolecule(
				i, mol_id, comp_id, std::get<std::vector<float>>(rx), std::get<std::vector<float>>(ry),
				std::get<std::vector<float>>(rz), std::get<std::vector<float>>(vx), std::get<std::vector<float>>(vy),
				std::get<std::vector<float>>(vz), std::get<std::vector<float>>(qw), std::get<std::vector<float>>(qx),
				std::get<std::vector<float>>(qy), std::get<std::vector<float>>(qz), std::get<std::vector<float>>(Lx),
				std::get<std::vector<float>>(Ly), std::get<std::vector<float>>(Lz));
		} else {
			m1 = fillMolecule(
				i, mol_id, comp_id, std::get<std::vector<double>>(rx), std::get<std::vector<double>>(ry),
				std::get<std::vector<double>>(rz), std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
				std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw), std::get<std::vector<double>>(qx),
				std::get<std::vector<double>>(qy), std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
				std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz));
		}
		ParticleData::MoleculeToParticleData(particle_buff[i + offset], m1);
    }

	Log::global_log->debug() << "[Adios2Reader] performing allgather" << std::endl;
	// MPI_IN_PLACE: the particles read by this process are already at their final position in particle_buff, and
	// MPI does not allow to pass the same memory as send and receive buffer.
	MPI_Allgatherv(MPI_IN_PLACE, 0, MPI_DATATYPE_NULL, particle_buff.data(), counts_array.data(),
	               displacements_array.data(), mpi_Particle, domainDecomp->getCommunicator());
	for (int j = 0; j < particle_buff.size(); j++) {
		Molecule m = Molecule(particle_buff[j].id, &components[particle_buff[j].cid], particle_buff[j].r[0],
							  particle_buff[j].r[1], particle_buff[j].r[2], particle_buff[j].v[0], particle_buff[j].v[1],
							  particle_buff[j].v[2], particle_buff[j].q[0], particle_buff[j].q[1], particle_buff[j].q[2],
							  particle_buff[j].q[3], particle_buff[j].D[0], particle_buff[j].D[1], particle_buff[j].D[2]);

        // only add particle if it is inside of the own domain!
        if(particleContainer->isInBoundingBox(m.r_arr().data())) {
            particleContainer->addParticle(m, true, false);
        }

        components[m.componentid()].incNumMolecules();
        domain->setglobalRotDOF(
        components[m.componentid()].getRotationalDegreesOfFreedom()
                + domain->getglobalRotDOF());
    }
#else
	for (int i = 0; i < particle_count; i++) {
		Molecule m;
		if (_single_precision) {
			m = fillMolecule(
				i, mol_id, comp_id, std::get<std::vector<float>>(rx), std::get<std::vector<float>>(ry),
				std::get<std::vector<float>>(rz), std::get<std::vector<float>>(vx), std::get<std::vector<float>>(vy),
				std::get<std::vector<float>>(vz), std::get<std::vector<float>>(qw), std::get<std::vector<float>>(qx),
				std::get<std::vector<float>>(qy), std::get<std::vector<float>>(qz), std::get<std::vector<float>>(Lx),
				std::get<std::vector<float>>(Ly), std::get<std::vector<float>>(Lz));
		} else {
			m = fillMolecule(
				i, mol_id, comp_id, std::get<std::vector<double>>(rx), std::get<std::vector<double>>(ry),
				std::get<std::vector<double>>(rz), std::get<std::vector<double>>(vx), std::get<std::vector<double>>(vy),
				std::get<std::vector<double>>(vz), std::get<std::vector<double>>(qw), std::get<std::vector<double>>(qx),
				std::get<std::vector<double>>(qy), std::get<std::vector<double>>(qz), std::get<std::vector<double>>(Lx),
				std::get<std::vector<double>>(Ly), std::get<std::vector<double>>(Lz));
		}

		// only add particle if it is inside of the own domain!
		if (particleContainer->isInBoundingBox(m.r_arr().data())) {
			particleContainer->addParticle(m, true, false);
		}

		components[m.componentid()].incNumMolecules();
		domain->setglobalRotDOF(components[m.componentid()].getRotationalDegreesOfFreedom() +
								domain->getglobalRotDOF());
	}
#endif


}

void Adios2Reader::initAdios2() {
  auto& domainDecomp = _simulation.domainDecomposition();

  try {
    //get adios2 instance
#ifdef ENABLE_MPI
		mainInstance = std::make_shared<adios2::ADIOS>(domainDecomp.getCommunicator());
#else
		mainInstance = std::make_shared<adios2::ADIOS>();
#endif
		io = std::make_shared<adios2::IO>(mainInstance->DeclareIO("Input"));

        io->SetEngine(_adios2enginetype);

        if (!engine) {
            Log::global_log->info() << "[Adios2Reader] Opening File for reading: " << _inputfile.c_str() << std::endl;
			engine = std::make_shared<adios2::Engine>(io->Open(_inputfile, adios2::Mode::Read));
        }
  }
    catch (std::invalid_argument& e) {
		std::ostringstream error_message;
        error_message << "[Adios2Reader] Invalid argument exception, STOPPING PROGRAM from rank"
                << domainDecomp.getRank() << ": " << e.what() << std::endl;
		MARDYN_EXIT(error_message.str());
    } catch (std::ios_base::failure& e) {
		std::ostringstream error_message;
        error_message << "[Adios2Reader] IO System base failure exception, STOPPING PROGRAM from rank "
                << domainDecomp.getRank() << ": " << e.what() << std::endl;
		MARDYN_EXIT(error_message.str());
    } catch (std::exception& e) {
		std::ostringstream error_message;
        error_message << "[Adios2Reader] Exception, STOPPING PROGRAM from rank"
                << domainDecomp.getRank() << ": " << e.what() << std::endl;
		MARDYN_EXIT(error_message.str());
    }
    Log::global_log->info() << "[Adios2Reader] Init complete." << std::endl;
};

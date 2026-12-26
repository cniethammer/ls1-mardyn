/** @file GlobalLogListener.cpp
 * @brief Set up the global logger for Catch2 based unit tests.
 *
 * Added to all Catch2 tests by mardyn_add_catch2_test(), see cmake/catch2.cmake.
 */

#include <catch2/reporters/catch_reporter_event_listener.hpp>
#include <catch2/reporters/catch_reporter_registrars.hpp>
#include <memory>

#include "utils/Logger.h"

namespace {

/** @brief Provide the global logger for the whole test run. */
class GlobalLogListener : public Catch::EventListenerBase {
public:
	using Catch::EventListenerBase::EventListenerBase;

	void testRunStarting(Catch::TestRunInfo const&) override {
		Log::global_log = std::make_unique<Log::Logger>(Log::Error);
	}

	void testRunEnded(Catch::TestRunStats const&) override { Log::global_log.reset(); }
};

}  // namespace

CATCH_REGISTER_LISTENER(GlobalLogListener)

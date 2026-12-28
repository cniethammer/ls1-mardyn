#include <catch2/catch_test_macros.hpp>
#include <string>
#include <vector>

#include "utils/String_utils.h"

TEST_CASE("join() returns an empty string for an empty vector", "[StringUtils]") {
	const std::vector<std::string> empty;
	CHECK(string_utils::join(empty, ", ") == "");
}

TEST_CASE("join() adds no delimiter for a single element", "[StringUtils]") {
	const std::vector<std::string> single{"a"};
	CHECK(string_utils::join(single, ", ") == "a");
}

TEST_CASE("join() puts the delimiter between all elements", "[StringUtils]") {
	const std::vector<std::string> strings{"a", "b", "c"};
	CHECK(string_utils::join(strings, ", ") == "a, b, c");

	const std::vector<int> numbers{1, 2, 3};
	CHECK(string_utils::join(numbers, ";") == "1;2;3");
}

TEST_CASE("join() keeps the delimiter if the last element occurs several times", "[StringUtils]") {
	const std::vector<std::string> lastRepeated{"a", "b", "a"};
	CHECK(string_utils::join(lastRepeated, ", ") == "a, b, a");

	const std::vector<std::string> allEqual{"x", "x"};
	CHECK(string_utils::join(allEqual, ", ") == "x, x");
}

TEST_CASE("join() keeps empty elements", "[StringUtils]") {
	const std::vector<std::string> withEmpty{"", "a", ""};
	CHECK(string_utils::join(withEmpty, ",") == ",a,");
}

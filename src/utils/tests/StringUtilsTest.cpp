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

TEST_CASE("toLowercase() converts upper case letters only", "[StringUtils]") {
	CHECK(string_utils::toLowercase("LinkedCells") == "linkedcells");
	CHECK(string_utils::toLowercase("already lower") == "already lower");
	CHECK(string_utils::toLowercase("C08-ES_1, 2") == "c08-es_1, 2");
	CHECK(string_utils::toLowercase("") == "");
}

TEST_CASE("toLowercase() does not change the original string", "[StringUtils]") {
	const std::string original = "SoA";
	CHECK(string_utils::toLowercase(original) == "soa");
	CHECK(original == "SoA");
}

TEST_CASE("toLowercase() keeps non-ASCII characters", "[StringUtils]") {
	// a umlaut (UTF-8) in the default locale
	CHECK(string_utils::toLowercase("L\xc3\xa4NGE") == "l\xc3\xa4nge");
}

TEST_CASE("trim() removes leading and trailing whitespace", "[StringUtils]") {
	CHECK(string_utils::trim("file.dat") == "file.dat");
	CHECK(string_utils::trim("  file.dat") == "file.dat");
	CHECK(string_utils::trim("file.dat\t ") == "file.dat");
	CHECK(string_utils::trim(" \tfile.dat\t ") == "file.dat");
}

TEST_CASE("trim() removes leading and trailing line breaks", "[StringUtils]") {
	// e.g. a value on its own line in an XML file
	CHECK(string_utils::trim("\n\t\tfile.dat\n\t") == "file.dat");
	// Windows line breaks
	CHECK(string_utils::trim("\r\n  file.dat\r\n") == "file.dat");
}

TEST_CASE("trim() keeps whitespace inside the string", "[StringUtils]") {
	CHECK(string_utils::trim(" my file.dat ") == "my file.dat");
	CHECK(string_utils::trim("\nfirst line\nsecond line\n") == "first line\nsecond line");
}

TEST_CASE("trim() returns an empty string if there is only whitespace", "[StringUtils]") {
	CHECK(string_utils::trim("") == "");
	CHECK(string_utils::trim(" \t\r\n") == "");
}

TEST_CASE("trim() removes only the given characters", "[StringUtils]") {
	CHECK(string_utils::trim("--option--", "-") == "option");
	CHECK(string_utils::trim(" -option- ", "-") == " -option- ");
}

TEST_CASE("split() returns the parts between the delimiters", "[StringUtils]") {
	const std::vector<std::string> expected{"a", "bc", "d"};
	CHECK(string_utils::split("a,bc,d", ',') == expected);
}

TEST_CASE("split() returns the whole string if there is no delimiter", "[StringUtils]") {
	const std::vector<std::string> expected{"a;b"};
	CHECK(string_utils::split("a;b", ',') == expected);
}

TEST_CASE("split() keeps empty parts", "[StringUtils]") {
	const std::vector<std::string> expected{"", "a", "", "b", ""};
	CHECK(string_utils::split(",a,,b,", ',') == expected);
}

TEST_CASE("split() returns one empty part for an empty string", "[StringUtils]") {
	const std::vector<std::string> expected{""};
	CHECK(string_utils::split("", ',') == expected);
}

TEST_CASE("split() does not remove whitespace", "[StringUtils]") {
	const std::vector<std::string> expected{"1", " 2", " 3 "};
	CHECK(string_utils::split("1, 2, 3 ", ',') == expected);
}

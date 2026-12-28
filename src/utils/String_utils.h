#pragma once

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

namespace string_utils {

/**
 * Joins the elements of a vector to a string.
 * @param vec Elements to be joined; they are written with operator<<.
 * @param delimiter String inserted between two elements.
 * @return Joined string, empty if vec is empty.
 */
template <typename T>
inline std::string join(const std::vector<T>& vec, const std::string& delimiter) {
	std::ostringstream ss;
	bool isFirst = true;
	for (const auto& elem : vec) {
		if (isFirst) {
			isFirst = false;
		} else {
			ss << delimiter;
		}
		ss << elem;
	}
	return ss.str();
}

/**
 * Converts a string to lower case.
 * @param s input string.
 * @return Copy of s in lower case.
 */
inline std::string toLowercase(std::string s) {
	// std::tolower() is only defined for values of unsigned char
	std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
	return s;
}

/**
 * Removes all leading and trailing whitespace from a std::string.
 * @param str
 * @param whitespace Characters to be removed. Default: space, tab (`\t`), line feed (`\n`), carriage return (`\r`),
 *                   form feed (`\f`) and vertical tab (`\v`), i.e. the same characters as std::isspace() in the
 *                   default locale.
 * @return trimmed string
 */
inline std::string trim(const std::string& str, const std::string& whitespace = " \t\n\r\f\v") {
	const auto strBegin = str.find_first_not_of(whitespace);
	if (strBegin == std::string::npos) {
		return "";
	}

	const auto strEnd = str.find_last_not_of(whitespace);
	const auto strRange = strEnd - strBegin + 1;

	return str.substr(strBegin, strRange);
}

/**
 * Split a given input string using a delimiter into a vector of substrings.
 * @param input The input string.
 * @param delimiter The delimiter.
 * @return Vector of substrings.
 */
inline std::vector<std::string> split(const std::string& input, const char delimiter ){
	size_t last = 0;
	size_t next = 0;
	std::vector<std::string> output;
	while ((next = input.find(delimiter, last)) != std::string::npos) {
		output.emplace_back(input.substr(last, next - last));
		last = next + 1;
	}
	output.emplace_back(input.substr(last));
	return output;
}

}  // namespace string_utils

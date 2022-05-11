#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace Xbat {
	namespace Util {

		void SplitString(const std::string &src, const std::string &delimiter, std::vector<std::string> &v);

		void SplitStringToMap(const std::string &src, const std::string &first, const std::string &second, std::unordered_map<std::string, std::string> &kv);

		void SplitMapToString(std::string &src, const std::string &first, const std::string &second, std::unordered_map<std::string, std::string> &kv);

	} // namespace util
} // namespace xbrother

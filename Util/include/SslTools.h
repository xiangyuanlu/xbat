#pragma once

#include <string>

namespace Xbat {
	namespace Util {
		std::string DesEcbEncrypt( std::string &clearTxt);
		std::string DesEcbDecrypt( std::string &cipherTxt);
	} // namespace util
} // namespace xbrother

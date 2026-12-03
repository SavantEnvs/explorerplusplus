// Fuzzes Explorer++'s mass-rename pattern expander ExpandMassRenamePattern (/F /L /U /B /E /N
// tokens: std::wregex counter loop with std::format padding, boost::locale case mapping and
// std::filesystem stem/extension of the file name).
// Input: <index byte> <pattern UTF-8> '\0' <file name UTF-8>.
#include "stdafx.h"
#include "MassRenameHelper.h"
#include "../Helper/StringHelper.h"
#include <boost/locale.hpp>
#include <codecvt>
#include <locale>
#include <cstdint>
#include <cstring>
#include <stdexcept>

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	// Same global locale setup the application does at startup (WinMain.cpp), with a fixed name
	// so results do not depend on the host environment. Set once, never changed by an input.
	boost::locale::generator gen;
	std::locale::global(gen("en_US.UTF-8"));
	return 0;
}

// Windows passes file names to ExpandMassRenamePattern as native UTF-16 wide strings, where a
// non-BMP character is a valid surrogate pair. On Linux wchar_t is UTF-32, and upstream's
// utf8StrToWstr (codecvt_utf8_utf16) would leave such a character as two lone surrogate units,
// which no real caller can produce and which std::filesystem::path then refuses to convert.
// Decode straight to UTF-32 code points instead; invalid UTF-8 still throws std::range_error.
static std::wstring Utf8ToWide(std::string_view s)
{
	std::wstring_convert<std::codecvt_utf8<wchar_t>, wchar_t> conv;
	return conv.from_bytes(s.data(), s.data() + s.size());
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1)
	{
		return -1;
	}
	int index = data[0];
	const char *rest = reinterpret_cast<const char *>(data + 1);
	size_t restSize = size - 1;
	const char *nul = static_cast<const char *>(memchr(rest, '\0', restSize));
	if (!nul)
	{
		return -1;
	}
	std::wstring pattern, filename;
	try
	{
		pattern = Utf8ToWide(std::string_view(rest, nul - rest));
		filename = Utf8ToWide(std::string_view(nul + 1, restSize - (nul - rest) - 1));
	}
	catch (const std::range_error &)
	{
		return -1;
	}
	auto out = ExpandMassRenamePattern(pattern, filename, index);
	volatile size_t n = out.size();
	(void) n;
	return 0;
}

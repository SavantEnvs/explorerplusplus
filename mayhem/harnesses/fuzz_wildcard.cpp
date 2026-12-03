// Fuzzes Explorer++'s wildcard matcher CheckWildcardMatch (used by filename filters, color rules,
// search and select-by-pattern), including the ':'-separated multi-pattern path that copies the
// pattern into a fixed 512-character buffer.
// Input: <flags byte> <pattern UTF-8> '\0' <file name UTF-8>. Bit 0 of the flags byte selects case
// sensitivity.
#include "stdafx.h"
#include "../Helper/StringHelper.h"
#include <cstdint>
#include <cstring>
#include <stdexcept>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	if (size < 1)
	{
		return -1;
	}
	BOOL caseSensitive = (data[0] & 1) ? TRUE : FALSE;
	const char *rest = reinterpret_cast<const char *>(data + 1);
	size_t restSize = size - 1;
	const char *nul = static_cast<const char *>(memchr(rest, '\0', restSize));
	if (!nul)
	{
		return -1;
	}
	std::wstring pattern, name;
	try
	{
		pattern = utf8StrToWstr(std::string_view(rest, nul - rest));
		name = utf8StrToWstr(std::string_view(nul + 1, restSize - (nul - rest) - 1));
	}
	catch (const std::range_error &)
	{
		return -1;
	}
	// The strings are NUL-terminated C strings in the API; an embedded NUL just ends them early.
	volatile BOOL r = CheckWildcardMatch(pattern.c_str(), name.c_str(), caseSensitive);
	(void) r;
	return 0;
}

// Out-of-line part of the Win32 stand-in: code-page conversions (ANSI treated as UTF-8).
#include <windows.h>
#include <codecvt>
#include <locale>
#include <string>

int WideCharToMultiByte(UINT, DWORD, const wchar_t *src, int cchSrc, char *dest, int cbDest,
	const char *, BOOL *)
{
	std::wstring in = cchSrc < 0 ? std::wstring(src, wcslen(src) + 1) : std::wstring(src, cchSrc);
	std::string out;
	try
	{
		std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
		out = conv.to_bytes(in);
	}
	catch (const std::range_error &)
	{
		return 0;
	}
	if (cbDest == 0)
	{
		return static_cast<int>(out.size());
	}
	if (static_cast<size_t>(cbDest) < out.size())
	{
		return 0;
	}
	memcpy(dest, out.data(), out.size());
	return static_cast<int>(out.size());
}

int MultiByteToWideChar(UINT, DWORD, const char *src, int cbSrc, wchar_t *dest, int cchDest)
{
	std::string in = cbSrc < 0 ? std::string(src, strlen(src) + 1) : std::string(src, cbSrc);
	std::wstring out;
	try
	{
		std::wstring_convert<std::codecvt_utf8<wchar_t>> conv;
		out = conv.from_bytes(in);
	}
	catch (const std::range_error &)
	{
		return 0;
	}
	if (cchDest == 0)
	{
		return static_cast<int>(out.size());
	}
	if (static_cast<size_t>(cchDest) < out.size())
	{
		return 0;
	}
	wmemcpy(dest, out.data(), out.size());
	return static_cast<int>(out.size());
}

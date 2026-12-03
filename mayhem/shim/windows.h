// Minimal Win32 API stand-in so Explorer++'s OS-independent parsers compile on Linux.
// Only types/constants and a few string helpers the fuzzed sources call; each helper mirrors the
// documented Win32 semantics (truncating StringCch*, in-place PathRemoveBlanks, ...).
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <locale>

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef uint32_t DWORD;
typedef unsigned int UINT;
typedef long LONG;
typedef LONG LSTATUS;
typedef long HRESULT;
typedef wchar_t WCHAR;
typedef wchar_t TCHAR;
typedef const wchar_t *LPCWSTR;
typedef wchar_t *LPWSTR;
typedef DWORD LCID;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#define _T(x) L##x
#define TEXT(x) L##x
#define S_OK ((HRESULT)0)
#define STRSAFE_E_INSUFFICIENT_BUFFER ((HRESULT)0x8007007AL)

// Accelerator flags (winuser.h).
#define FVIRTKEY TRUE
#define FNOINVERT 0x02
#define FSHIFT 0x04
#define FCONTROL 0x08
#define FALT 0x10

#define LOCALE_USER_DEFAULT 0x0400
#define LCMAP_LOWERCASE 0x00000100
#define LCMAP_UPPERCASE 0x00000200
#define CP_ACP 0
#define CP_UTF8 65001

inline int lstrlen(const wchar_t *s)
{
	return s ? static_cast<int>(wcslen(s)) : 0;
}
#define lstrlenW lstrlen

inline const std::locale &ShimUtf8Locale()
{
	static const std::locale loc("C.UTF-8");
	return loc;
}

inline int LCMapString(LCID, DWORD flags, const wchar_t *src, int cchSrc, wchar_t *dest, int cchDest)
{
	if (cchSrc < 0)
	{
		cchSrc = static_cast<int>(wcslen(src)) + 1;
	}
	if (cchDest < cchSrc)
	{
		return 0;
	}
	const auto &facet = std::use_facet<std::ctype<wchar_t>>(ShimUtf8Locale());
	for (int i = 0; i < cchSrc; i++)
	{
		wchar_t c = src[i];
		if (flags & LCMAP_LOWERCASE)
		{
			c = facet.tolower(c);
		}
		else if (flags & LCMAP_UPPERCASE)
		{
			c = facet.toupper(c);
		}
		dest[i] = c;
	}
	return cchSrc;
}
#define LCMapStringW LCMapString

// The narrow ANSI code page is treated as UTF-8 here.
int WideCharToMultiByte(UINT codePage, DWORD flags, const wchar_t *src, int cchSrc, char *dest,
	int cbDest, const char *defaultChar, BOOL *usedDefaultChar);
int MultiByteToWideChar(UINT codePage, DWORD flags, const char *src, int cbSrc, wchar_t *dest,
	int cchDest);

// StringCch* stand-ins with the documented truncating, always-NUL-terminating behaviour.
#pragma once
#include <windows.h>

inline HRESULT StringCchCopyN(wchar_t *dest, size_t cchDest, const wchar_t *src, size_t cchSrc)
{
	if (cchDest == 0)
	{
		return STRSAFE_E_INSUFFICIENT_BUFFER;
	}
	size_t i = 0;
	while (i < cchSrc && src[i] != L'\0')
	{
		if (i == cchDest - 1)
		{
			dest[i] = L'\0';
			return STRSAFE_E_INSUFFICIENT_BUFFER;
		}
		dest[i] = src[i];
		i++;
	}
	dest[i] = L'\0';
	return S_OK;
}

inline HRESULT StringCchCopy(wchar_t *dest, size_t cchDest, const wchar_t *src)
{
	return StringCchCopyN(dest, cchDest, src, static_cast<size_t>(-1));
}

inline HRESULT StringCchCatN(wchar_t *dest, size_t cchDest, const wchar_t *src, size_t cchSrc)
{
	size_t len = 0;
	while (len < cchDest && dest[len] != L'\0')
	{
		len++;
	}
	if (len == cchDest)
	{
		return STRSAFE_E_INSUFFICIENT_BUFFER;
	}
	return StringCchCopyN(dest + len, cchDest - len, src, cchSrc);
}

inline HRESULT StringCchCat(wchar_t *dest, size_t cchDest, const wchar_t *src)
{
	return StringCchCatN(dest, cchDest, src, static_cast<size_t>(-1));
}

// MSVC's wcstok_s has the same contract as C95 wcstok with a context pointer.
inline wchar_t *wcstok_s(wchar_t *str, const wchar_t *delim, wchar_t **context)
{
	return wcstok(str, delim, context);
}

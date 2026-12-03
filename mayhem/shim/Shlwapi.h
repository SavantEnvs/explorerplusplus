// PathRemoveBlanks stand-in: strips leading and trailing spaces in place.
#pragma once
#include <windows.h>

inline void PathRemoveBlanks(wchar_t *path)
{
	if (path == nullptr)
	{
		return;
	}
	wchar_t *start = path;
	while (*start == L' ')
	{
		start++;
	}
	size_t len = wcslen(start);
	while (len > 0 && start[len - 1] == L' ')
	{
		len--;
	}
	memmove(path, start, len * sizeof(wchar_t));
	path[len] = L'\0';
}

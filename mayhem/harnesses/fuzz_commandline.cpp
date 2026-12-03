// Fuzzes Explorer++'s command-line parser: CommandLine::Parse (CommandLineSplitter's PEGTL grammar
// followed by CLI11 option parsing, transformers and the --application-crashed tuple option).
// The input is the raw UTF-8 command line, as the process would receive it.
#include "stdafx.h"
#include "CommandLine.h"
#include "../Helper/StringHelper.h"
#include <cstdint>
#include <iostream>
#include <stdexcept>

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	// CLI11 prints parse errors / --help to stdout/stderr through app.exit(); silence them so the
	// fuzzer's output stays readable. No parser state depends on the stream state.
	std::cout.setstate(std::ios::failbit);
	std::cerr.setstate(std::ios::failbit);
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	std::wstring commandLine;
	try
	{
		// The application obtains the command line as UTF-16 from GetCommandLine(); bytes that
		// are not valid UTF-8 have no wide-string form, so they can't be a command line.
		commandLine = utf8StrToWstr(std::string_view(reinterpret_cast<const char *>(data), size));
	}
	catch (const std::range_error &)
	{
		return -1;
	}

	auto result = CommandLine::Parse(commandLine);
	if (auto *settings = std::get_if<CommandLine::Settings>(&result))
	{
		volatile size_t n = settings->directories.size() + settings->filesToSelect.size();
		(void) n;
	}
	return 0;
}

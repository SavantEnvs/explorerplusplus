// Fuzzes Explorer++'s plugin manifest loader: Plugins::parseManifest(path) reads a plugin.json
// with nlohmann::json and maps it onto Manifest/Command/PluginShortcutKey, including the
// accelerator-string parser (Plugins::parseAccelerator) and ACCELERATOR_MAPPINGS lookup.
// The input is written to a per-process scratch file and loaded through the public entry point.
#include "stdafx.h"
#include "Plugins/Manifest.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <unistd.h>

static std::string g_path;

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	const char *tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp && *tmp ? tmp : "/tmp") + "/eppmanifestXXXXXX";
	int fd = mkstemp(tmpl.data());
	if (fd < 0)
	{
		abort();
	}
	close(fd);
	g_path = tmpl;
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	FILE *f = fopen(g_path.c_str(), "wb");
	if (!f)
	{
		abort();
	}
	fwrite(data, 1, size, f);
	fclose(f);

	// No try/catch: parseManifest catches only nlohmann::json::exception, and its one caller
	// (PluginManager::AttemptToLoadPlugin) has no handler, so any other exception that escapes
	// here would terminate Explorer++ and is reported as a defect.
	auto manifest = Plugins::parseManifest(std::filesystem::path(g_path));
	if (manifest)
	{
		volatile size_t n = manifest->commands.size() + manifest->shortcutKeys.size();
		(void) n;
	}
	return 0;
}

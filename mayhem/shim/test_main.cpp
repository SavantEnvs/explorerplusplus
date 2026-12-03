// gtest main for the Linux build of upstream's unit tests. Mirrors the locale setup of
// Explorer++/TestExplorer++/Main.cpp (boost::locale generator, en_US.UTF-8), which the
// MassRenameHelper tests rely on; the rest of that file is Win32 (COM/OLE initialisation).
#include <boost/locale.hpp>
#include <gtest/gtest.h>

int main(int argc, char **argv)
{
	boost::locale::generator gen;
	std::locale::global(gen("en_US.UTF-8"));
	testing::InitGoogleTest(&argc, argv);
	return RUN_ALL_TESTS();
}

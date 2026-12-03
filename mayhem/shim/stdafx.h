// Linux stand-in for Explorer++'s Windows precompiled header (Explorer++/Explorer++/stdafx.h).
// build.sh places a copy of it beside the copied upstream sources, because every upstream .cpp
// does #include "stdafx.h" (found in its own directory first).
#pragma once
#include <windows.h>
#include <Shlwapi.h>
#include <strsafe.h>

#include <boost/algorithm/string.hpp>
#include <boost/algorithm/string/join.hpp>

#define GLOG_NO_ABBREVIATED_SEVERITIES
#include <glog/logging.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <functional>
#include <list>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#!/usr/bin/env bash
#
# mayhem/build.sh — build this repo's fuzz harness(es). EDIT per repo.
#
# Runs inside the commit image (mayhem/Dockerfile) as `mayhem` in /mayhem. The base image
# (ghcr.io/savantenvs/base) already exports the build contract — use these, don't redefine:
#   CC, CXX             stock clang / clang++
#   LIB_FUZZING_ENGINE  -fsanitize=fuzzer   (link into each harness that has a LLVMFuzzer entry)
#   SANITIZER_FLAGS     -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
#                       (ASan + UBSan, both set to HALT — so Mayhem catches memory AND UB defects)
#   DEBUG_FLAGS         -g -gdwarf-3   (DWARF debug info — always on for fuzz/standalone builds,
#                       independent of the sanitizer off-switch; DWARF version must be < 4)
#   RUST_DEBUG_FLAGS    -C debuginfo=2 -C force-frame-pointers=yes -C llvm-args=-gdwarf-3
#                       (thread through RUSTFLAGS on every cargo-fuzz build)
#   GO_DEBUG_FLAGS      -gcflags=all=-N -l
#                       (thread through go build / go-fuzz-build so the linked ELF keeps symbols)
#   SRC                 /mayhem (the repo source)
#
# Contract: build EVERYTHING here — one runnable binary per fuzz harness, AND the project's test
# suite (so mayhem/test.sh only has to RUN it, never compile). Keep it ADDITIVE (build upstream as
# upstream documents; don't edit upstream files). IMPORTANT: build the PROJECT ITSELF with
# $SANITIZER_FLAGS and $DEBUG_FLAGS (not just the harness) so the fuzzed code is instrumented
# AND carries DWARF < 4 symbols — otherwise ASan/UBSan only see the harness, not the library
# you're trying to find bugs in, and backtraces won't resolve project source lines. Build the TEST
# suite with the project's NORMAL flags (a clean, independent build) so test.sh stays an honest
# functional oracle and won't false-fail on benign UB. Leave the test binary/runner where test.sh
# expects it.
set -euo pipefail

# clang rejects SOURCE_DATE_EPOCH='' (empty) — it must be unset or a valid integer.
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

# Build knobs come from the ENVIRONMENT (overridable), with sane defaults — no if-statements,
# just parameter-expansion fallbacks. Default sanitizers are the base's ASan+UBSan (halting); override
# per build via the Dockerfile's `--build-arg SANITIZER_FLAGS="..."`.
# NB: SANITIZER_FLAGS uses `=` (no colon) on purpose — `=` only fills when the var is UNSET, so an
# explicit EMPTY value (`--build-arg SANITIZER_FLAGS=`) is honored and builds with NO sanitizers
# (useful when you want the program's natural crash / full backtrace, not an ASan report). The other
# knobs use `:=` (default on empty too). MAYHEM_JOBS sets build parallelism (falls back to nproc).
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
# DEBUG_FLAGS carries DWARF debug info INDEPENDENTLY of the sanitizer off-switch (so an empty
# SANITIZER_FLAGS still yields DWARF symbols). DWARF MUST be < 4 (Mayhem triage can't read >=4); clang-19's
# plain `-g` emits DWARF-5, so `-gdwarf-3` is explicit. Apply $DEBUG_FLAGS to the fuzz/harness/standalone
# builds (NOT the test/oracle build). Rust/Go carry the same intent via their language flags below.
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${RUST_DEBUG_FLAGS:=-C debuginfo=2 -C force-frame-pointers=yes -C llvm-args=-gdwarf-3}"
: "${GO_DEBUG_FLAGS:=-gcflags=all=-N -l}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
# COVERAGE_FLAGS: empty by default → no effect on the normal oracle build. Set it via the Dockerfile's
# `--build-arg COVERAGE_FLAGS="-fprofile-instr-generate -fcoverage-mapping"` to instrument the TEST
# build for source-coverage measurement (how much of the project the test suite actually exercises —
# a quality signal for the oracle; complements the anti-reward-hack sabotage check). APPEND it to the
# test build's compile+link flags in step 3 (NOT the fuzz build); after `test.sh` runs, merge with
# `llvm-profdata` and report with `llvm-cov`. Empty value is honored (`=`, not `:=`).
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS RUST_DEBUG_FLAGS GO_DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"

# Explorer++ is a Win32 application built with MSBuild + vcpkg; there is no Linux build. Its
# OS-independent parsers are compiled here against a small Win32 stand-in (mayhem/shim/). Every
# upstream .cpp starts with #include "stdafx.h", which the compiler resolves in the source file's own
# directory first, so the sources are copied (unmodified, except the one portability fix below) to
# mayhem/build/src beside the stand-in stdafx.h. -fdebug-prefix-map points debug info back at the
# real upstream paths, so backtraces show Explorer++/... source lines.
B="$SRC/mayhem/build"
S="$B/src"
mkdir -p "$S" "$B/fuzz" "$B/test"
rm -rf "$S/Explorer++" "$S/Helper" "$S/TestExplorer++"
cp -r "$SRC/Explorer++/Explorer++" "$SRC/Explorer++/Helper" "$SRC/Explorer++/TestExplorer++" "$S/"
cp "$SRC/mayhem/shim/stdafx.h" "$S/Explorer++/stdafx.h"
cp "$SRC/mayhem/shim/stdafx.h" "$S/Helper/stdafx.h"
cp "$SRC/mayhem/shim/pch.h" "$S/TestExplorer++/pch.h"
# Portability fix: Plugins::parseManifest opens std::ifstream(path.wstring()), an MSVC-only
# wchar_t* overload; libstdc++ takes the std::filesystem::path itself.
sed -i 's/std::ifstream inputStream(manifestPath.wstring());/std::ifstream inputStream(manifestPath);/' \
	"$S/Explorer++/Plugins/Manifest.cpp"
grep -q 'std::ifstream inputStream(manifestPath);' "$S/Explorer++/Plugins/Manifest.cpp"
# Portability fix: Manifest.h forward-declares `namespace std { namespace filesystem { class path; } }`,
# which matches MSVC's STL but not libstdc++ (path lives in an inline ABI namespace there, so the
# forward declaration creates a second, ambiguous class). Include <filesystem> instead.
python3 - "$S/Explorer++/Plugins/Manifest.h" <<'PY'
import re, sys
p = sys.argv[1]
s = open(p).read()
s2, n = re.subn(r"namespace std\s*\{\s*namespace filesystem\s*\{\s*class path;\s*\}\s*\}",
                "#include <filesystem>", s)
assert n == 1, "Manifest.h forward declaration not found"
open(p, "w").write(s2)
PY

INC=(-I"$S/Explorer++" -I"$SRC/mayhem/shim"
	-I/opt/toolchains/deps/magic_enum-0.9.7/include -I/opt/toolchains/deps/sol2-3.5.0/include
	-I/usr/include/lua5.4)
CXXSTD=(-std=c++20 -DGLOG_USE_GLOG_EXPORT -fdebug-prefix-map="$S"="$SRC/Explorer++")
LIBS=(-lglog -llua5.4 -lboost_locale)

SRCS=(Explorer++/CommandLine.cpp Explorer++/CommandLineSplitter.cpp
	Explorer++/Plugins/Manifest.cpp Explorer++/Plugins/AcceleratorParser.cpp
	Explorer++/MassRenameHelper.cpp Helper/StringHelper.cpp)

# build_lib <outdir> <flags...>: the project sources + the Win32 stand-in, as objects in <outdir>.
build_lib() {
	local out="$1"; shift
	local objs=()
	for f in "${SRCS[@]}"; do
		local o="$out/$(echo "$f" | tr '/+' '__').o"
		$CXX "${CXXSTD[@]}" "$@" "${INC[@]}" -c "$S/$f" -o "$o"
		objs+=("$o")
	done
	$CXX "${CXXSTD[@]}" "$@" "${INC[@]}" -c "$SRC/mayhem/shim/win_shim.cpp" -o "$out/win_shim.o"
	objs+=("$out/win_shim.o")
	rm -f "$out/libexplorerpp.a"
	ar rcs "$out/libexplorerpp.a" "${objs[@]}"
}

# 1) The project, sanitized + coverage-instrumented (so the fuzzed code is what libFuzzer sees).
FUZZ_FLAGS=($SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link)
build_lib "$B/fuzz" "${FUZZ_FLAGS[@]}"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$B/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/fuzz/standalone_main.o"

# 2) Each harness twice: libFuzzer binary + standalone reproducer.
for h in commandline manifest wildcard massrename; do
	$CXX "${CXXSTD[@]}" "${FUZZ_FLAGS[@]}" "${INC[@]}" -c "$SRC/mayhem/harnesses/fuzz_$h.cpp" \
		-o "$B/fuzz/fuzz_$h.o"
	$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/fuzz/fuzz_$h.o" \
		"$B/fuzz/libexplorerpp.a" "$B/fuzz/lsan_off.o" "${LIBS[@]}" -o "/mayhem/fuzz_$h"
	$CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/fuzz/standalone_main.o" "$B/fuzz/fuzz_$h.o" \
		"$B/fuzz/libexplorerpp.a" "$B/fuzz/lsan_off.o" "${LIBS[@]}" -o "/mayhem/fuzz_$h-standalone"
done

# 3) Upstream's own gtest unit tests for these modules, with normal flags (no sanitizers).
#    CommandLineTest.cpp is left out: it needs FormatCrashedDataForCommandLine from the Win32 crash
#    handler (CrashHandlerHelper.cpp).
build_lib "$B/test" -O1 -g $COVERAGE_FLAGS
TESTS=(CommandLineSplitterTest AcceleratorParserTest ManifestTest StringHelperTest MassRenameHelperTest)
$CXX "${CXXSTD[@]}" -O1 -g $COVERAGE_FLAGS -c "$SRC/mayhem/shim/test_main.cpp" -o "$B/test/test_main.o"
tobjs=("$B/test/test_main.o")
for t in "${TESTS[@]}"; do
	$CXX "${CXXSTD[@]}" -O1 -g $COVERAGE_FLAGS "${INC[@]}" -c "$S/TestExplorer++/$t.cpp" -o "$B/test/$t.o"
	tobjs+=("$B/test/$t.o")
done
$CXX $COVERAGE_FLAGS "${tobjs[@]}" "$B/test/libexplorerpp.a" "${LIBS[@]}" -lgtest -pthread \
	-o "$B/test/explorerpp_tests"

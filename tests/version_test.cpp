// Host unit test for the release version comparison in src/version.hpp.
//
// The production header is used by update.cpp for the in-app update check
// against GitHub releases.  This test compiles on any host with a C++17
// compiler and has no dependency on VitaSDK, Conan, ImGui or fmt.

#include "version.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace
{
int failures = 0;

void check(bool condition, const char* what)
{
    if (!condition)
    {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
    else
    {
        std::printf("ok: %s\n", what);
    }
}
} // namespace

int main()
{
    using pkgi::compare_versions;
    using pkgi::is_newer_version;

    // Equal versions, with and without the leading "v".
    check(compare_versions("v0.61-test1", "0.61-test1") == 0,
          "leading v is ignored");
    check(compare_versions("V0.61", "0.61") == 0, "uppercase V is ignored");
    check(!is_newer_version("v0.61-test1", "0.61-test1"),
          "identical versions are not newer");
    check(compare_versions(" 0.61 ", "v0.61") == 0,
          "surrounding whitespace is trimmed");

    // Numeric core ordering and missing components treated as zero.
    check(is_newer_version("v0.62", "0.61-test1"), "newer minor is newer");
    check(is_newer_version("v0.60.1", "0.60"), "newer patch is newer");
    check(!is_newer_version("v0.59", "0.61-test1"), "older minor is not newer");
    check(compare_versions("v0.61", "0.61.0") == 0,
          "missing core components compare as zero");
    check(is_newer_version("v0.61.1", "0.61"),
          "extra core component beats missing one");
    check(is_newer_version("v1.0", "0.99"), "major wins over minor");
    check(compare_versions("v0.061", "0.61") == 0,
          "leading zeros in core components are numeric");

    // Stable release beats a pre-release of the same core; no downgrade to
    // an older upstream tag from our own pre-release build.
    check(!is_newer_version("v0.60", "0.61-test1"),
          "older stable is not offered to a newer pre-release");
    check(is_newer_version("v0.61", "0.61-test1"),
          "stable release is newer than its pre-release");
    check(!is_newer_version("v0.61-test1", "0.61"),
          "pre-release is not newer than its stable release");

    // Pre-release suffix ordering (natural numeric comparison, case-folded).
    check(is_newer_version("v0.61-test2", "0.61-test1"),
          "higher suffix number is newer");
    check(!is_newer_version("v0.61-test1", "0.61-test2"),
          "lower suffix number is not newer");
    check(is_newer_version("v0.61-test10", "0.61-test2"),
          "suffix numbers compare numerically, not lexicographically");
    check(is_newer_version("v0.61-beta4", "0.61-beta3"),
          "beta suffix numbers order naturally");
    check(is_newer_version("v0.61-TEST2", "0.61-test1"),
          "suffix comparison is case-insensitive");
    check(compare_versions("", "") == 0, "empty versions compare equal");
    check(!is_newer_version("", "0.61-test1"),
          "empty candidate is not newer than a real version");

    if (failures != 0)
    {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("version.hpp tests: OK\n");
    return EXIT_SUCCESS;
}

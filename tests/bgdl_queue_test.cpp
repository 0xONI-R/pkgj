// Host unit test for the PKGj LiveArea queue serialisation/parsing logic.
//
// The production implementation lives in src/bgdlqueue.hpp and is included by
// src/pkgi.cpp.  This test compiles on any host with a C++17 compiler and has
// no dependency on VitaSDK, Conan, ImGui or fmt.

#include "bgdlqueue.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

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

BgdlQueueEntry make_entry(int type, const char* content, const char* name,
                          const char* url, const char* zrif)
{
    return BgdlQueueEntry{type, content, name, url, zrif};
}
} // namespace

int main()
{
    // 1. Round-trip of a realistic queue (game + DLC).
    {
        const std::vector<BgdlQueueEntry> original = {
                make_entry(0x16, "PCSA00001", "Some Game",
                           "https://example.invalid/pkg/PCSA00001.pkg",
                           "00010000000000000000000000000000"),
                make_entry(0x17, "PCSA00001-DLC1", "Some Game DLC",
                           "https://example.invalid/pkg/DLC1.pkg",
                           "00010000000000000000000000000001"),
        };

        const std::string text = pkgi::bgdlqueue::serialize(original);
        const std::string expected =
                "22\tPCSA00001\tSome Game\t"
                "https://example.invalid/pkg/PCSA00001.pkg\t"
                "00010000000000000000000000000000\n"
                "23\tPCSA00001-DLC1\tSome Game DLC\t"
                "https://example.invalid/pkg/DLC1.pkg\t"
                "00010000000000000000000000000001\n";
        check(text == expected, "serialize uses tab-separated on-disk format");

        std::vector<std::string> warnings;
        const auto parsed = pkgi::bgdlqueue::parse(text, &warnings);
        check(warnings.empty(), "round-trip produces no warnings");
        check(parsed.size() == original.size(), "round-trip keeps entry count");
        bool equal = parsed.size() == original.size();
        for (size_t i = 0; equal && i < parsed.size(); ++i)
        {
            equal = parsed[i].type == original[i].type &&
                    parsed[i].content == original[i].content &&
                    parsed[i].name == original[i].name &&
                    parsed[i].url == original[i].url &&
                    parsed[i].zrif == original[i].zrif;
        }
        check(equal, "round-trip preserves every field");
    }

    // 2. Duplicate content ids are not queued twice.
    {
        std::vector<BgdlQueueEntry> entries;
        const auto a = make_entry(0x16, "PCSA00002", "A", "https://a", "zrif");
        const auto b = make_entry(0x16, "PCSA00003", "B", "https://b", "zrif");
        check(pkgi::bgdlqueue::add_unique(entries, a), "add_unique adds a new entry");
        check(!pkgi::bgdlqueue::add_unique(entries, a),
              "add_unique rejects a duplicate content id");
        check(pkgi::bgdlqueue::add_unique(entries, b), "add_unique adds a second entry");
        check(entries.size() == 2, "queue holds two unique entries");
    }

    // 3. Malformed, invalid-type and incomplete lines are skipped, valid ones kept.
    {
        const std::string text =
                "\n"
                "22\tPCSA00004\tGood\thttps://good\tzrif-good\n"
                "malformed-line-without-tabs\n"
                "badtype\tPCSA00005\tBadType\thttps://x\tz\n"
                "22\tPCSA00006\tIncomplete\thttps://no-zrif\t\n"
                "22\tPCSA00007\tAlso Good\thttps://good2\tzrif2\n";

        std::vector<std::string> warnings;
        const auto parsed = pkgi::bgdlqueue::parse(text, &warnings);
        check(parsed.size() == 2, "only well-formed entries are parsed");
        check(parsed.size() == 2 && parsed[0].content == "PCSA00004" &&
                      parsed[1].content == "PCSA00007",
              "well-formed entries keep their order");
        check(warnings.size() == 3, "one warning per skipped line");
    }

    // 4. Empty input.
    {
        std::vector<std::string> warnings;
        const auto parsed = pkgi::bgdlqueue::parse("", &warnings);
        check(parsed.empty() && warnings.empty(), "empty queue parses to nothing");
    }

    if (failures != 0)
    {
        std::fprintf(stderr, "%d check(s) failed\n", failures);
        return EXIT_FAILURE;
    }
    std::printf("all queue smoke checks passed\n");
    return EXIT_SUCCESS;
}

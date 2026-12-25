#pragma once

// Persistent PKGj-side queue of installs waiting for a free LiveArea slot.
//
// When the shell's background download queue is busy, PKGj parks installs in
// <config folder>/bgdl_queue.txt and feeds them to LiveArea from the main loop
// as soon as the shell accepts new jobs.  The file is a plain text table with
// one entry per line, fields separated by tabs:
//
//     type <TAB> content <TAB> name <TAB> url <TAB> zrif
//
// This header is self-contained (only the standard library) so the parser and
// serialiser can be unit-tested on the host without the Vita/ImGui build.

#include <stdexcept>
#include <string>
#include <vector>

struct BgdlQueueEntry
{
    int type = 0;
    std::string content;
    std::string name;
    std::string url;
    std::string zrif;
};

namespace pkgi
{
namespace bgdlqueue
{
// Serialises entries in the on-disk format.
inline std::string serialize(const std::vector<BgdlQueueEntry>& entries)
{
    std::string text;
    for (const auto& entry : entries)
    {
        text += std::to_string(entry.type);
        text += '\t';
        text += entry.content;
        text += '\t';
        text += entry.name;
        text += '\t';
        text += entry.url;
        text += '\t';
        text += entry.zrif;
        text += '\n';
    }
    return text;
}

// Parses the on-disk format.  Malformed, incomplete and invalid-type lines are
// skipped; a human-readable reason for each skipped line is appended to
// `warnings` when it is not null.
inline std::vector<BgdlQueueEntry> parse(
        const std::string& text, std::vector<std::string>* warnings = nullptr)
{
    std::vector<BgdlQueueEntry> entries;

    size_t start = 0;
    while (start < text.size())
    {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const auto line = text.substr(start, end - start);
        start = end + 1;
        if (line.empty())
            continue;

        std::vector<std::string> fields;
        size_t field_start = 0;
        while (fields.size() < 4)
        {
            const auto separator = line.find('\t', field_start);
            if (separator == std::string::npos)
                break;
            fields.push_back(line.substr(field_start, separator - field_start));
            field_start = separator + 1;
        }
        if (fields.size() != 4)
        {
            if (warnings)
                warnings->push_back("bgdl queue: ignoring a malformed line");
            continue;
        }
        fields.push_back(line.substr(field_start));

        BgdlQueueEntry entry;
        try
        {
            entry.type = std::stoi(fields[0]);
        }
        catch (const std::exception&)
        {
            if (warnings)
                warnings->push_back(
                        "bgdl queue: ignoring a line with an invalid type");
            continue;
        }
        entry.content = fields[1];
        entry.name = fields[2];
        entry.url = fields[3];
        entry.zrif = fields[4];
        if (entry.content.empty() || entry.url.empty() || entry.zrif.empty())
        {
            if (warnings)
                warnings->push_back("bgdl queue: ignoring an incomplete line");
            continue;
        }

        entries.push_back(entry);
    }

    return entries;
}

// Appends the entry unless an entry with the same content id already exists.
// Returns true when the queue was modified.
inline bool add_unique(
        std::vector<BgdlQueueEntry>& entries, const BgdlQueueEntry& entry)
{
    for (const auto& existing : entries)
        if (existing.content == entry.content)
            return false;

    entries.push_back(entry);
    return true;
}
} // namespace bgdlqueue
} // namespace pkgi

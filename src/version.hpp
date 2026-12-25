#pragma once

#include <cctype>
#include <string>
#include <vector>

// Version comparison for the GitHub release update check.
//
// Release tags look like "v0.61-test1", "v0.61", "v0.60.2" etc., while the
// running build reports PKGI_VERSION ("0.61-test1").  A plain string compare
// treats "0.61" and "0.61-test1" as unrelated and can offer a downgrade, so
// split the tag into a numeric core (major.minor[.patch...]) and an optional
// pre-release suffix and compare them in that order.
//
// Ordering rules:
//   * numeric core is compared component by component, missing components = 0;
//   * if the core is equal, a version without a suffix (stable release) is
//     newer than any version with a suffix;
//   * two suffixes are compared naturally (case-insensitive, digit runs as
//     numbers) so "test2" < "test10" and "beta4" < "rc1".
namespace pkgi
{
namespace version_detail
{
inline std::string trim(const std::string& value)
{
    size_t begin = 0;
    size_t end   = value.size();
    while (begin < end &&
           std::isspace(static_cast<unsigned char>(value[begin])))
        ++begin;
    while (end > begin &&
           std::isspace(static_cast<unsigned char>(value[end - 1])))
        --end;
    return value.substr(begin, end - begin);
}

inline int compare_suffix(const std::string& a, const std::string& b)
{
    size_t i = 0;
    size_t j = 0;
    while (i < a.size() && j < b.size())
    {
        const bool a_digit = std::isdigit(static_cast<unsigned char>(a[i]));
        const bool b_digit = std::isdigit(static_cast<unsigned char>(b[j]));
        if (a_digit && b_digit)
        {
            size_t i_end = i;
            while (i_end < a.size() &&
                   std::isdigit(static_cast<unsigned char>(a[i_end])))
                ++i_end;
            size_t j_end = j;
            while (j_end < b.size() &&
                   std::isdigit(static_cast<unsigned char>(b[j_end])))
                ++j_end;
            // Compare digit runs by value; strip leading zeros manually to
            // avoid allocating/overflowing on long runs.
            size_t i_num = i;
            size_t j_num = j;
            while (i_num + 1 < i_end && a[i_num] == '0') ++i_num;
            while (j_num + 1 < j_end && b[j_num] == '0') ++j_num;
            const size_t i_len = i_end - i_num;
            const size_t j_len = j_end - j_num;
            if (i_len != j_len)
                return i_len < j_len ? -1 : 1;
            const int cmp = a.compare(i_num, i_len, b, j_num, j_len);
            if (cmp != 0)
                return cmp < 0 ? -1 : 1;
            i = i_end;
            j = j_end;
            continue;
        }
        const unsigned char ac =
                static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(a[i])));
        const unsigned char bc =
                static_cast<unsigned char>(std::tolower(static_cast<unsigned char>(b[j])));
        if (ac != bc)
            return ac < bc ? -1 : 1;
        ++i;
        ++j;
    }
    if (i == a.size() && j == b.size())
        return 0;
    return i == a.size() ? -1 : 1;
}
} // namespace version_detail

struct Version
{
    std::vector<int> core;
    std::string      suffix;
};

inline Version parse_version(const std::string& tag)
{
    std::string s = version_detail::trim(tag);
    if (!s.empty() && (s[0] == 'v' || s[0] == 'V'))
        s.erase(s.begin());

    std::string core_part = s;
    std::string suffix;
    const auto sep = s.find_first_of("-+");
    if (sep != std::string::npos)
    {
        core_part = s.substr(0, sep);
        suffix    = s.substr(sep + 1);
    }

    Version result;
    result.suffix = suffix;

    size_t pos = 0;
    while (pos <= core_part.size())
    {
        const auto dot = core_part.find('.', pos);
        const std::string component = core_part.substr(
                pos,
                dot == std::string::npos ? std::string::npos : dot - pos);
        int value = 0;
        bool has_digit = false;
        for (const char c : component)
        {
            if (!std::isdigit(static_cast<unsigned char>(c)))
                break;
            has_digit = true;
            if (value < 1000000)
                value = value * 10 + (c - '0');
        }
        result.core.push_back(has_digit ? value : 0);
        if (dot == std::string::npos)
            break;
        pos = dot + 1;
    }
    return result;
}

// Returns <0 if a is older than b, 0 if equal, >0 if a is newer than b.
inline int compare_versions(const std::string& a, const std::string& b)
{
    const Version va = parse_version(a);
    const Version vb = parse_version(b);
    const size_t count =
            va.core.size() > vb.core.size() ? va.core.size() : vb.core.size();
    for (size_t i = 0; i < count; ++i)
    {
        const int x = i < va.core.size() ? va.core[i] : 0;
        const int y = i < vb.core.size() ? vb.core[i] : 0;
        if (x != y)
            return x < y ? -1 : 1;
    }

    if (va.suffix.empty() && vb.suffix.empty())
        return 0;
    // A stable release (no suffix) is newer than a pre-release of the same core.
    if (va.suffix.empty())
        return 1;
    if (vb.suffix.empty())
        return -1;
    return version_detail::compare_suffix(va.suffix, vb.suffix);
}

inline bool is_newer_version(const std::string& candidate,
                             const std::string& current)
{
    return compare_versions(candidate, current) > 0;
}
} // namespace pkgi

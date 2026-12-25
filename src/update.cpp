#include "dialog.hpp"
#include "curlhttp.hpp"
#include "file.hpp"
#include "pkgi.hpp"
#include "version.hpp"

#include <boost/scope_exit.hpp>

#include <cctype>
#include <utility>
#include <vector>

// GitHub Releases API — newest release of this fork (including pre-releases;
// use the list endpoint because /releases/latest skips pre-releases and the
// 0xONI-R test releases are marked as pre-releases).
#define PKGj_RELEASES_API \
    "https://api.github.com/repos/0xONI-R/pkgj/releases?per_page=1"

namespace
{
std::string release_tag;
std::string download_url;

// GitHub returns pretty-printed JSON ("key": "value" with whitespace after
// the colon), so skip whitespace around the ':' instead of matching exact
// substrings.  Finds the next occurrence of "key": "value" starting at
// `from`; returns the decoded value and the position just past the closing
// quote.
static bool find_json_string(
        const std::string& json,
        const std::string& key,
        size_t from,
        std::string& value,
        size_t& next)
{
    const auto token = "\"" + key + "\"";
    while (true)
    {
        const auto key_pos = json.find(token, from);
        if (key_pos == std::string::npos)
            return false;

        size_t pos = key_pos + token.size();
        while (pos < json.size() &&
               std::isspace(static_cast<unsigned char>(json[pos])))
            ++pos;
        if (pos >= json.size() || json[pos] != ':')
        {
            from = key_pos + token.size();
            continue;
        }
        ++pos;
        while (pos < json.size() &&
               std::isspace(static_cast<unsigned char>(json[pos])))
            ++pos;
        if (pos >= json.size() || json[pos] != '"')
        {
            from = key_pos + token.size();
            continue;
        }
        ++pos;

        std::string result;
        while (pos < json.size() && json[pos] != '"')
        {
            if (json[pos] == '\\' && pos + 1 < json.size())
            {
                ++pos;
                if (json[pos] == '"')       result += '"';
                else if (json[pos] == '\\') result += '\\';
                else if (json[pos] == '/')  result += '/';
                else                        result += json[pos];
            }
            else
            {
                result += json[pos];
            }
            ++pos;
        }
        if (pos >= json.size())
            return false;
        value = std::move(result);
        next  = pos + 1;
        return true;
    }
}

// Minimal JSON string extractor: finds  "key": "value"  and returns the value.
static std::string extract_json_str(
        const std::string& json, const std::string& key)
{
    std::string value;
    size_t next = 0;
    if (!find_json_string(json, key, 0, value, next))
        return {};
    return value;
}

// Find the browser_download_url for the first .vpk asset in a JSON releases
// response.  Each asset object contains "browser_download_url": "...".
static std::string find_vpk_url(const std::string& json)
{
    size_t search_from = 0;
    std::string url;
    size_t next = 0;
    while (find_json_string(
            json, "browser_download_url", search_from, url, next))
    {
        if (url.size() > 4 && url.substr(url.size() - 4) == ".vpk")
            return url;
        search_from = next;
    }
    return {};
}

void start_download()
{
    try
    {
        LOGF("Downloading PKGj update {}", release_tag);

        const auto filename = fmt::format(
                "{}/pkgj-{}.vpk", pkgi_get_config_folder(), release_tag);

        pkgi_dialog_message("Downloading update", 0);

        try
        {
            const auto file = pkgi_create(filename.c_str());
            BOOST_SCOPE_EXIT_ALL(&)
            {
                pkgi_close(file);
            };

            CurlHttp http;
            http.start(download_url, 0);
            std::vector<uint8_t> data(64 * 1024);
            while (true)
            {
                const auto read = http.read(data.data(), data.size());
                if (read == 0)
                    break;
                pkgi_write(file, data.data(), read);
            }

            LOGF("PKGj update downloaded successfully");
        }
        catch (...)
        {
            LOGF("PKGj update download failed, removing partial file");
            pkgi_rm(filename.c_str());
            throw;
        }

        pkgi_dialog_message(
                fmt::format(
                        "The update has been downloaded to {}, install "
                        "it through VitaShell.",
                        filename)
                        .c_str());
    }
    catch (const std::exception& e)
    {
        pkgi_dialog_error(fmt::format("Download failed: {}", e.what()).c_str());
    }
}

void update_thread()
{
    try
    {
        if (!pkgi_is_module_present("NoNpDrm"))
            pkgi_dialog_error(
                    "NoNpDrm not found. Games cannot be installed or played.");

        while (pkgi_dialog_is_open())
        {
            pkgi_sleep(20);
        }

        LOGF("Checking for updates at: {}", PKGj_RELEASES_API);

        // Fetch the GitHub Releases JSON
        CurlHttp http;
        http.start(PKGj_RELEASES_API, 0);

        constexpr size_t MAX_BYTES = 256 * 1024;
        std::vector<uint8_t> buf;
        buf.reserve(32 * 1024);
        size_t pos = 0;
        while (true)
        {
            if (pos == buf.size())
                buf.resize(pos + 4096);
            int64_t n = 0;
            try { n = http.read(buf.data() + pos, buf.size() - pos); }
            catch (...) { break; }
            if (n == 0)
                break;
            pos += static_cast<size_t>(n);
            if (pos > MAX_BYTES)
                break;
        }
        buf.resize(pos);

        const std::string json(
                reinterpret_cast<const char*>(buf.data()), buf.size());

        // Parse tag_name (e.g. "v0.60") and the .vpk download URL
        const auto tag = extract_json_str(json, "tag_name");
        if (tag.empty())
        {
            LOGF("Update check: could not parse tag_name from API response");
            return;
        }

        LOGF("Latest release: {}", tag);

        // Compare semantically: strips the leading 'v', handles numeric core
        // and pre-release suffixes ("0.61-test1"), and never offers a downgrade.
        if (!pkgi::is_newer_version(tag, PKGI_VERSION))
        {
            LOGF("Already on latest version {} (latest release is {})",
                 PKGI_VERSION,
                 tag);
            return;
        }

        const auto vpk_url = find_vpk_url(json);
        if (vpk_url.empty())
        {
            LOGF("Update check: no .vpk asset found in release {}", tag);
            return;
        }

        release_tag  = tag;
        download_url = vpk_url;

        pkgi_dialog_question(
                fmt::format(
                        "New PKGj version {} is available!\nDo you want to "
                        "download it?",
                        tag)
                        .c_str(),
                {{"Yes",
                  [] {
                      pkgi_start_thread(
                              "pkgj_update_download", &start_download);
                  }},
                 {"No", [] {}}});
    }
    catch (const std::exception& e)
    {
        LOGF("Update check failed: {}", e.what());
        pkgi_dialog_error(
                fmt::format("Update check failed: {}", e.what()).c_str());
    }
}
}

void start_update_thread()
{
    pkgi_start_thread("pkgj_update", &update_thread);
}

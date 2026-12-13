#pragma once
/// @file
/// Report a problem: the GitHub issue URL that opens the bug form filled in (issue #79, greta's design).
#include <cstddef>
#include <string>

namespace rty::app::report {

/// @addtogroup app
/// @{

/// The longest URL report_url() makes. GitHub documents no limit, only "414 URI Too Long"; browsers and
/// ShellExecute take far more, so this keeps a safe margin.
constexpr size_t MAX_URL = 6144;

/// Percent-encodes UTF-8 text for a URL query value: everything but A-Z a-z 0-9 - _ . ~ becomes %XX.
/// @param text The text, UTF-8.
/// @return It, encoded.
std::string encode(const std::string& text);

/// The issue's title: the first non-empty line of what went wrong, trimmed, at most 80 characters (cut ones end
/// with "…").
/// @param what What went wrong, UTF-8.
/// @return The title, UTF-8.
std::string title(const std::string& what);

/// The URL of a new issue from the bug form (.github/ISSUE_TEMPLATE/bug.yml), its fields filled in by their ids:
/// title, version, what, details. Longer than max: the details' "Settings:" lines are cut from the end first,
/// ending in "  (settings shortened)"; still too long, what went wrong is cut.
/// @param version The app's version, "0.1.0".
/// @param what What went wrong, in the user's words, UTF-8.
/// @param details What's sent with it, UTF-8, lines ending in LF or CR LF: the last warning first if there is one,
/// then Copy details' text, its settings last.
/// @param max The longest URL to make.
/// @return The URL.
std::string url(const std::string& version, const std::string& what, const std::string& details, size_t max = MAX_URL);
/// Whether url() has to cut the report to fit: GitHub's form then gets only its start (Ada's line under the buttons).
/// @param version The app's version.
/// @param what What went wrong, UTF-8.
/// @param details What's sent with it, UTF-8.
/// @param max The longest URL to make.
/// @return True if something is cut.
bool cut(const std::string& version, const std::string& what, const std::string& details, size_t max = MAX_URL);
/// What Copy the report copies, for someone with a GitHub account to post: what went wrong and the details under
/// their headings, whole (nothing cut), lines ending in CR LF for the clipboard. No title line (Ben).
/// @param what What went wrong, UTF-8.
/// @param details What's sent with it, UTF-8.
/// @return The text, UTF-8.
std::string text(const std::string& what, const std::string& details);

/// @}

}  // namespace rty::app::report

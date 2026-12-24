#pragma once
/// @file
/// What the message pill above the subtitle shows (greta's SPEC §5: the app's messages aren't subtitles): its kinds,
/// how long each stays, and which may replace which. No window here: main.cpp draws it.
#include <cstdint>
#include <optional>
#include <string>

namespace rty::app {

/// @addtogroup app
/// @{

/// A message's kind: how it looks and how long it stays.
enum class PillKind {
    Info,      ///< something to know; goes after a while
    Progress,  ///< something under way (a download); stays until replaced or ended
    Warning,   ///< something went wrong and what to do; stays longer, also as a tray notification
};

/// One message.
struct PillMessage {
    PillKind kind = PillKind::Info;  ///< its kind
    std::string text;                ///< what it says, UTF-8
    float progress = -1;             ///< Progress: how far, 0..1, for the bar; -1: no bar
    bool download = false;           ///< Info, Warning: about a download, outdated once one starts or ends
};

/// The pill's messages: a lasting one (Progress) and a short one shown over it. When the short one ends the lasting
/// one comes back, so "The speech model is already downloading" doesn't end a download's progress.
class Pill {
public:
    static constexpr int INFO_MS = 8000;          ///< an info message's time
    static constexpr int SHORT_MS = 4000;         ///< a short info's ("Speech model ready")
    static constexpr int WARNING_MS = 15000;      ///< a warning's
    static constexpr int WARNING_HOLD_MS = 4000;  ///< info doesn't replace a warning this young

    /// Shows a message: Progress replaces the lasting one, the others the short one.
    /// @param m The message.
    /// @param now_ms The time now, any clock in ms.
    /// @param ms How long it stays, for all but Progress; 0: its kind's time (INFO_MS, WARNING_MS).
    /// @return False if it wasn't taken: info in a warning's first WARNING_HOLD_MS.
    bool show(const PillMessage& m, int64_t now_ms, int ms = 0);
    /// Ends the lasting message (the download finished or stopped).
    void end_progress() { lasting_.reset(); }
    /// Ends the short message if it's about a download: one starts or ended, so "Download cancelled" is no longer true.
    void end_download_news() {
        if (short_ && short_->download) short_.reset();
    }
    /// Ends every message (IPC `pill clear`, for tests).
    void clear() {
        lasting_.reset();
        short_.reset();
    }
    /// What shows now.
    /// @param now_ms The time now.
    /// @return The message, or none: the pill is hidden.
    std::optional<PillMessage> current(int64_t now_ms) const;
    /// When what shows changes by itself (a short message ends).
    /// @param now_ms The time now.
    /// @return The ms until then, or -1 if it won't.
    int64_t next_change(int64_t now_ms) const;

private:
    std::optional<PillMessage> lasting_;  ///< the progress under way
    std::optional<PillMessage> short_;    ///< shown over it until ends_
    int64_t shown_ = 0;                   ///< when short_ was shown
    int64_t ends_ = 0;                    ///< when short_ ends
};

/// @}

}  // namespace rty::app

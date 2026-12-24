#pragma once
/// @file
/// The settings pages' IDs: what links, Back and IPC (`settings-page <id>`) name a page by, whatever language its
/// title is in. A plugin's page goes by its title as the plugin wrote it, in lower case.
#include <string>

/// The settings pages' IDs.
namespace rty::app::page_id {

/// @addtogroup app
/// @{

inline const std::string HOME = "home";                       ///< Home
inline const std::string SUBTITLES = "subtitles";             ///< Subtitles
inline const std::string OUTPUTS = "where subtitles go";      ///< Where subtitles go (the ID is not shown)
inline const std::string LISTENING = "listening";             ///< Listening
inline const std::string LISTENING_OLD = "speech detection";  ///< Listening before nav v4 (the ID is not shown)
inline const std::string SPEECH_MODEL = "speech model";       ///< Speech model (the ID is not shown)
inline const std::string SHORTCUTS = "shortcuts";             ///< Shortcuts
inline const std::string PLUGINS = "plugins";                 ///< Plugins
inline const std::string ABOUT = "about and help";            ///< About and help (the ID is not shown)

/// @}

}  // namespace rty::app::page_id

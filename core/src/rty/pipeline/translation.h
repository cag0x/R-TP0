#pragma once
/// @file
/// The translation stage (#87): settled sentences in, the same in another language out, on a thread of its own.
#include <chrono>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "rty/core/logging.h"
#include "rty/models/engine.h"
#include "rty/models/translator.h"

namespace rty::pipeline {

/// @addtogroup host
/// @{

/// Sits between the glue and the outputs: the UI thread hands it every result (take()), and it hands each back, in
/// the same order, through the callback given to the constructor, from its own thread. Final sentences in another
/// language than the target come back translated, with what was said in Result::original; everything else comes back
/// as it was. Off (no translator or no target): take() returns false and the caller delivers the result itself.
class Translation {
public:
    /// What the stage is doing, for IPC and, later, the settings page.
    enum class State {
        Off,                ///< no translator or no language: results go straight on
        Loading,            ///< the translator loads its model; results wait
        Ready,              ///< translating
        LoadFailed,         ///< the model didn't load: results go on untranslated
        NeedsAuthorization  ///< the translator needs a sign-in or an API key: results go on untranslated
    };

    /// A stage that is off.
    /// @param parent The logger its "Translation" logger derives from.
    /// @param pass_on Gets every result taken, translated or not, in order; called on the stage's thread, so it only
    ///        posts the result to the UI thread.
    Translation(const logging::Logger& parent, std::function<void(models::Result)> pass_on);
    /// Stops the thread. A translation in progress finishes first: a translator must not block for long.
    ~Translation();
    Translation(const Translation&) = delete;
    Translation& operator=(const Translation&) = delete;

    /// Turns the stage on with a translator and the language wanted, or off. The translator loads its model on the
    /// stage's thread; results taken meanwhile wait for it. The sentences kept as context are forgotten.
    /// @param translator The translator, which must outlive the stage or the next use(); nullptr: off.
    /// @param target The language wanted ("en", "de"...); "": off.
    /// @param model_path The model to load, "" for none.
    void use(models::Translator* translator, const std::string& target, const std::wstring& model_path);
    /// Offers a result. UI thread.
    /// @param result The result.
    /// @return True if the stage took it (it comes back through pass_on); false if it's off.
    bool take(const models::Result& result);

    /// How it's doing. Any thread.
    struct Status {
        State state = State::Off;  ///< what it's doing
        std::string target;        ///< the language wanted; "" when off
        int translated = 0;        ///< sentences translated since use()
        int failed = 0;            ///< sentences passed on untranslated because the translator gave none
        double last_ms = 0;        ///< the last translation's time, from take() to pass_on
        std::string why;           ///< the last thing that went wrong; "" if nothing
    };
    /// How it's doing.
    /// @return A copy.
    Status status() const;
    /// A state's name, as IPC shows it.
    /// @param state The state.
    /// @return "off", "loading", "ready", "load-failed" or "needs-authorization".
    static const char* state_name(State state);

    /// How many settled sentences before the current one the translator gets as context.
    static constexpr size_t CONTEXT = 3;

private:
    /// A result waiting, with when it was taken.
    struct Item {
        models::Result result;                           ///< as taken
        std::chrono::steady_clock::time_point taken_at;  ///< for Status::last_ms
    };
    /// The thread: loads, then translates or passes on each item.
    void run();
    /// Translates one final result or returns it as it is.
    /// @param item The item.
    /// @return What goes on.
    models::Result handle(const Item& item);

    logging::Logger log_;                          ///< "Translation"
    std::function<void(models::Result)> pass_on_;  ///< where results go
    mutable std::mutex mutex_;                     ///< guards everything below
    std::condition_variable wake_;                 ///< new work, a new translator, or stop
    models::Translator* translator_ = nullptr;     ///< the one in use
    std::wstring model_path_;                      ///< what it loads
    bool load_pending_ = false;                    ///< use() was called and the thread hasn't loaded yet
    std::deque<Item> queue_;                       ///< taken, not yet passed on
    std::vector<models::Translated> before_;       ///< the last CONTEXT sentences and their translations
    Status status_;                                ///< what status() returns
    bool stop_ = false;                            ///< the destructor wants the thread to end
    std::thread thread_;                           ///< run()
};

/// @}

}  // namespace rty::pipeline

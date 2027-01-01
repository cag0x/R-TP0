/// @file
/// Implementation of rty/pipeline/translation.h.
/// @ingroup host
#include "rty/pipeline/translation.h"

namespace rty::pipeline {

using models::RESULT_CLEAR;
using models::RESULT_FINAL;
using models::RESULT_PARTIAL;
using models::RESULT_RESTART;
using models::TranslationStatus;

Translation::Translation(const logging::Logger& parent, std::function<void(models::Result)> pass_on)
    : log_("Translation", parent), pass_on_(std::move(pass_on)), thread_([this] { run(); }) {}  // not shown

Translation::~Translation() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    wake_.notify_all();
    thread_.join();
}

void Translation::use(models::Translator* translator, const std::string& target, const std::wstring& model_path) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        bool on = translator && !target.empty();
        translator_ = on ? translator : nullptr;
        model_path_ = model_path;
        load_pending_ = on;
        before_.clear();
        status_ = Status{};
        status_.state = on ? State::Loading : State::Off;
        status_.target = on ? target : "";
    }
    LOG_INFO(log_, "%s", translator && !target.empty() ? ("into " + target).c_str() : "off");
    wake_.notify_all();
}

bool Translation::take(const models::Result& result) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!translator_) return false;
        // A newer provisional line replaces one still waiting: only the latest would show anyway.
        auto plain_partial = [](const models::Result& x) {
            return (x.flags & RESULT_PARTIAL) &&
                   !(x.flags & (RESULT_FINAL | RESULT_CLEAR | RESULT_RESTART | models::RESULT_NEW_PARAGRAPH));
        };
        if (plain_partial(result) && !queue_.empty() && plain_partial(queue_.back().result))
            queue_.back() = {result, std::chrono::steady_clock::now()};
        else
            queue_.push_back({result, std::chrono::steady_clock::now()});
    }
    wake_.notify_all();
    return true;
}

Translation::Status Translation::status() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return status_;
}

const char* Translation::state_name(State state) {
    switch (state) {
    case State::Off:
        return "off";
    case State::Loading:
        return "loading";
    case State::Ready:
        return "ready";
    case State::LoadFailed:
        return "load-failed";
    case State::NeedsAuthorization:
        return "needs-authorization";
    }
    return "off";
}

void Translation::run() {
    std::unique_lock<std::mutex> lock(mutex_);
    for (;;) {
        wake_.wait(lock, [this] { return stop_ || load_pending_ || !queue_.empty(); });
        if (stop_) return;
        if (load_pending_) {
            load_pending_ = false;
            models::Translator* translator = translator_;
            std::wstring path = model_path_;
            lock.unlock();
            bool loaded = translator->load(path);  // may take seconds: not under the lock
            lock.lock();
            if (translator_ == translator && !load_pending_) {
                status_.state = loaded ? State::Ready : State::LoadFailed;
                if (!loaded) status_.why = "the translator couldn't load its model";  // not shown: IPC only
            }
            continue;
        }
        Item item = std::move(queue_.front());
        queue_.pop_front();
        lock.unlock();
        models::Result out = handle(item);
        pass_on_(std::move(out));
        lock.lock();
    }
}

models::Result Translation::handle(const Item& item) {
    const models::Result& r = item.result;
    models::Translator* translator;
    models::TranslationRequest request;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (r.flags & (RESULT_CLEAR | RESULT_RESTART)) before_.clear();  // a new talk: the old one isn't context
        translator = status_.state == State::Ready ? translator_ : nullptr;
        // Only settled sentences, once each; provisional words and the same language go on as they are.
        if (!translator || !(r.flags & RESULT_FINAL) || r.text.empty() || r.language == status_.target) return r;
        request = {r.text, r.language, status_.target, before_};
    }
    models::Translation t = translator->translate(request);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - item.taken_at).count();
    std::lock_guard<std::mutex> lock(mutex_);
    if (translator != translator_) return r;  // switched meanwhile: this answer is for another target
    if (t.status != TranslationStatus::Ok) {
        ++status_.failed;
        status_.why = t.why;
        if (t.status == TranslationStatus::NeedsAuthorization) status_.state = State::NeedsAuthorization;
        LOG_WARN(log_, "not translated: %s", t.why.c_str());
        return r;
    }
    ++status_.translated;
    status_.last_ms = ms;
    before_.push_back({r.text, t.text});
    if (before_.size() > CONTEXT) before_.erase(before_.begin());
    models::Result out = r;
    out.original = r.text;
    out.text = t.text;
    LOG_DEBUG(log_, "%.0f ms: %s", ms, t.text.c_str());
    return out;
}

}  // namespace rty::pipeline

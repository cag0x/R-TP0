#include "rty/graphs/store.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <new>
#include <optional>

namespace rty::graphs {

/// Values with the same distance in time, one after the other.
struct Run {
    double t;        ///< the first value's time
    float dt;        ///< the time between two; 0: there is one
    uint32_t count;  ///< how many values
    uint32_t lost;   ///< values lost before it
    bool gap;        ///< whether a gap is before it: values lost, or a pause
};

/// A stretch of one store: values from the front, their runs from the back. All pages have the same size, so any store
/// can reuse the oldest one.
struct Page {
    static constexpr uint32_t WORDS = 15744;                      ///< the room for values and runs, in floats
    static constexpr uint32_t BUCKET = 64;                        ///< values that share one low and high
    static constexpr uint32_t RUN = sizeof(Run) / sizeof(float);  ///< a run's room
    Page* next;                                                   ///< the store's next page
    uint32_t values;                                              ///< how many values it holds
    uint32_t runs;                                                ///< how many runs
    float low[WORDS / BUCKET];   ///< each bucket's smallest value, so that a long stretch is read quickly
    float high[WORDS / BUCKET];  ///< each bucket's largest
    union {
        float value[WORDS];    ///< the values
        Run run[WORDS / RUN];  ///< the runs: see at()
    };

    /// A run.
    /// @param i Its number, 0 for the first.
    /// @return The run.
    Run& at(uint32_t i) { return run[WORDS / RUN - 1 - i]; }
    /// Makes it empty.
    void clear() {
        next = nullptr;
        values = runs = 0;
    }
};
static_assert(Page::WORDS % Page::RUN == 0 && sizeof(Page) <= 65536);

static constexpr float INF = std::numeric_limits<float>::infinity();  ///< more than any value

/// When a run ends.
/// @param r The run.
/// @return Its last value's time.
static double end_of(const Run& r) { return r.t + (r.count - 1) * (double)r.dt; }

/// Finds a run's first value at or after a time.
/// @param r The run.
/// @param time The time.
/// @return Its number in the run; the run's count if there is none.
static uint32_t index_at(const Run& r, double time) {
    if (r.t >= time) return 0;
    if (r.count == 1) return 1;
    return (uint32_t)std::min<double>(std::ceil((time - r.t) / r.dt), r.count);
}

/// Widens a point to hold more values.
/// @param p The point.
/// @param low The smallest of them; NaN changes nothing.
/// @param high The largest.
static void widen(Point& p, float low, float high) {
    if (low < p.low) p.low = low;
    if (high > p.high) p.high = high;
}

/// The smallest and largest of a page's values.
/// @param p The page.
/// @param a The first value.
/// @param b The one after the last.
/// @return A point with them; low > high if all are NaN.
static Point range(const Page& p, uint32_t a, uint32_t b) {
    Point s{0, INF, -INF, false};
    while (a < b) {
        if (a % Page::BUCKET == 0 && b - a >= Page::BUCKET) {
            widen(s, p.low[a / Page::BUCKET], p.high[a / Page::BUCKET]);
            a += Page::BUCKET;
        } else {
            widen(s, p.value[a], p.value[a]);
            ++a;
        }
    }
    return s;
}

void Store::plot(double t, const float* values, size_t count, double rate) {
    if (!shown_.load(std::memory_order_relaxed) || !count) return;
    if (busy_.exchange(true, std::memory_order_acquire)) {
        refused_.fetch_add(count, std::memory_order_relaxed);
        return;
    }
    if (!std::isfinite(t) || t <= last_ || !(rate > 0) || !std::isfinite(rate) || (count > 1 && count > rate) ||
        count > VALUES) {
        refused_.fetch_add(count, std::memory_order_relaxed);
    } else {
        uint32_t head = head_.load(std::memory_order_relaxed), n = (uint32_t)count;
        uint32_t room = VALUES - (values_head_ - values_tail_.load(std::memory_order_acquire));
        if (head - tail_.load(std::memory_order_acquire) == BLOCKS || count > room) {
            losing_ += n;
            lost_.fetch_add(count, std::memory_order_relaxed);
        } else {
            uint32_t at = values_head_ % VALUES, part = std::min(n, VALUES - at);
            std::memcpy(values_ + at, values, part * sizeof(float));
            std::memcpy(values_, values + part, (n - part) * sizeof(float));
            blocks_[head % BLOCKS] = {t, n > 1 ? (float)(1 / rate) : 0, n, losing_};
            values_head_ += n;
            losing_ = 0;
            last_ = t + (n - 1) / rate;
            head_.store(head + 1, std::memory_order_release);
        }
    }
    busy_.store(false, std::memory_order_release);
}

Store::~Store() {
    std::lock_guard<std::mutex> lock(all_.mutex_);
    while (Page* p = first_) {
        first_ = p->next;
        delete p;
        all_.used_ -= sizeof(Page);
    }
    all_.used_ -= sizeof(Store);
    all_.stores_.erase(std::find(all_.stores_.begin(), all_.stores_.end(), this));
}

void Store::read(double from, double to, int columns, View& out) const {
    out.points.clear();
    out.gaps.clear();
    std::lock_guard<std::mutex> lock(all_.mutex_);
    if (!(from < to) || columns < 1) return;
    const double width = (to - from) / columns;
    // A page goes as a whole, so it may hold values older than all graphs show.
    const double start = std::max({from, all_.newest_ - all_.keep_, all_.cut_});
    std::optional<Point> before;       // the last value left of the picture, until it's in out
    double end = 0;                    // the last value's time so far
    double column = -1;                // of the last point
    bool any = false, joined = false;  // joined: a line leads on from the last point
    for (Page* p = first_; p; p = p->next) {
        uint32_t base = 0;  // the run's first value in the page
        for (uint32_t k = 0; k < p->runs; base += p->at(k++).count) {
            const Run& r = p->at(k);
            if (r.gap && any && r.t > start && end < to) {
                if (!out.gaps.empty() && r.t - out.gaps.back().from < width) {
                    out.gaps.back().to = r.t;
                    out.gaps.back().lost += r.lost;
                } else {
                    out.gaps.push_back({std::max(end, start), r.t, r.lost});
                }
                if (r.t - end >= width) joined = false;
            }
            any = true;
            end = end_of(r);
            uint32_t i = index_at(r, start);
            if (i && start == from) {
                float v = p->value[base + i - 1];
                joined = v == v;
                before.reset();
                if (joined) before = {r.t + (i - 1) * (double)r.dt, v, v, false};
            }
            while (i < r.count) {
                double t = r.t + i * (double)r.dt;
                if (before) out.points.push_back(*before);
                before.reset();
                if (t >= to) {  // the one after
                    float v = p->value[base + i];
                    if (v == v) out.points.push_back({t, v, v, joined});
                    return;
                }
                double c = std::clamp(std::floor((t - from) / width), 0.0, columns - 1.0);  // rounding
                uint32_t next = std::clamp(index_at(r, std::min(from + (c + 1) * width, to)), i + 1, r.count);
                Point s = range(*p, base + i, base + next);
                bool number = s.low <= s.high;
                if (number) {
                    if (c == column) {
                        widen(out.points.back(), s.low, s.high);
                    } else {
                        out.points.push_back({t, s.low, s.high, joined});
                        column = c;
                    }
                }
                joined = number;
                i = next;
            }
        }
    }
    if (before) out.points.push_back(*before);
}

Stores::Stores(std::function<uint64_t()> free_bytes) : free_bytes_(std::move(free_bytes)) {}
Stores::~Stores() = default;

uint64_t Stores::allowed() const { return std::min(wanted_, (free_bytes_() + used_) / 2); }

Page* Stores::take_oldest() {
    Store* of = nullptr;
    double first = std::numeric_limits<double>::infinity();
    for (Store* s : stores_) {
        double end = s->first_ ? end_of(s->first_->at(s->first_->runs - 1)) : first;
        if (end < first) first = end, of = s;
    }
    if (!of) return nullptr;
    cut_ = std::max(cut_, first);
    Page* p = of->first_;
    of->first_ = p->next;
    if (!of->first_) of->last_page_ = nullptr;
    return p;
}

bool Stores::shrink(uint64_t room) {
    uint64_t most = allowed();
    while (used_ + room > most) {
        Page* p = take_oldest();
        if (!p) return false;
        delete p;
        used_ -= sizeof(Page);
        most = std::min(most, allowed());
    }
    return true;
}

Page* Stores::new_page() {
    Page* p = nullptr;
    if (used_ + sizeof(Page) <= allowed() && (p = new (std::nothrow) Page)) {
        used_ += sizeof(Page);
    } else {
        p = take_oldest();
    }
    if (p) p->clear();
    return p;
}

std::unique_ptr<Store> Stores::add() {
    std::lock_guard<std::mutex> lock(mutex_);
    if ((stores_.size() + 1) * sizeof(Store) > allowed()) return nullptr;  // before shrink() drops values for nothing
    if (!shrink(sizeof(Store))) return nullptr;
    try {
        stores_.reserve(stores_.size() + 1);
    } catch (const std::bad_alloc&) {
        return nullptr;
    }
    std::unique_ptr<Store> s(new (std::nothrow) Store(*this));
    if (!s) return nullptr;
    stores_.push_back(s.get());
    used_ += sizeof(Store);
    return s;
}

void Stores::append(Store& s, double t, float dt, const float* v, uint32_t n) {
    bool gap = s.missing_ || (s.any_ && t - s.end_ > std::max(0.1, 5 * s.spacing_));
    while (n) {
        Page* p = s.last_page_;
        Run* r = p && p->runs ? &p->at(p->runs - 1) : nullptr;
        if (gap || !r) {
            r = nullptr;
        } else if (r->count == 1 && n == 1) {
            r->dt = (float)(t - r->t);  // the second single value sets the run's distance
        } else if (std::fabs(r->t + r->count * (double)r->dt - t) > 0.01 * r->dt || (n > 1 && dt != r->dt)) {
            r = nullptr;
        }
        uint32_t used = p ? p->values + Page::RUN * (p->runs + !r) : Page::WORDS;
        if (used >= Page::WORDS) {
            if (!(p = new_page())) {
                s.lost_.fetch_add(n, std::memory_order_relaxed);
                s.missing_ += n;
                return;
            }
            (s.last_page_ ? s.last_page_->next : s.first_) = p;
            s.last_page_ = p;
            used = Page::RUN;
            r = nullptr;
        }
        uint32_t take = std::min(n, Page::WORDS - used);
        if (!r) {
            r = &p->at(p->runs++);
            *r = {t, take > 1 ? dt : 0, 0, (uint32_t)std::min<uint64_t>(s.missing_, UINT32_MAX), gap};
        }
        for (uint32_t i = 0; i < take; ++i) {
            uint32_t at = p->values++, b = at / Page::BUCKET;
            if (at % Page::BUCKET == 0) p->low[b] = INF, p->high[b] = -INF;
            p->value[at] = v[i];
            if (v[i] < p->low[b]) p->low[b] = v[i];
            if (v[i] > p->high[b]) p->high[b] = v[i];
        }
        r->count += take;
        double end = t + (take - 1) * (double)dt;
        s.spacing_ = take > 1 ? dt : s.any_ ? end - s.end_ : 0;
        s.end_ = end;
        s.any_ = true;
        s.missing_ = 0;
        newest_ = std::max(newest_, end);
        gap = false;
        t += take * (double)dt;
        v += take;
        n -= take;
    }
}

void Stores::drain() {
    std::lock_guard<std::mutex> lock(mutex_);
    shrink(0);
    for (Store* s : stores_) {
        uint32_t head = s->head_.load(std::memory_order_acquire), tail = s->tail_.load(std::memory_order_relaxed);
        uint32_t at = s->values_tail_.load(std::memory_order_relaxed);
        for (; tail != head; ++tail) {
            const Store::Block b = s->blocks_[tail % Store::BLOCKS];
            uint32_t from = at % Store::VALUES, part = std::min<uint32_t>(b.count, Store::VALUES - from);
            s->missing_ += b.lost;
            append(*s, b.t, b.dt, s->values_ + from, part);
            if (part < b.count) append(*s, b.t + part * (double)b.dt, b.dt, s->values_, b.count - part);
            at += b.count;
            s->values_tail_.store(at, std::memory_order_release);
            s->tail_.store(tail + 1, std::memory_order_release);
        }
    }
    for (Store* s : stores_)
        while (Page* p = s->first_) {
            if (end_of(p->at(p->runs - 1)) >= newest_ - keep_) break;
            s->first_ = p->next;
            if (!s->first_) s->last_page_ = nullptr;
            delete p;
            used_ -= sizeof(Page);
        }
}

void Stores::keep(double seconds) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        keep_ = std::min(3600.0, std::max(5.0, seconds));  // NaN: 5
    }
    drain();
}

uint64_t Stores::limit(uint64_t bytes) {
    std::lock_guard<std::mutex> lock(mutex_);
    wanted_ = std::max(bytes, MIN_LIMIT);
    shrink(0);
    return allowed();
}

uint64_t Stores::used() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return used_;
}

double Stores::fits() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::clamp(newest_ - cut_, 0.0, keep_);
}

}  // namespace rty::graphs

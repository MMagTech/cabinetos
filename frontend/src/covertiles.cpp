#include "covertiles.h"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "covercache.h"
#include "imagecodec.h"
#include "romm.h"

namespace covertiles {
namespace {

const std::string kStandIn = "standin:";

// Good enough that a tile shows no blocks on a 4K panel; about 60 KB a cover.
constexpr int kQuality = 90;

bool isTile(const std::string& key) {
    return !romm::coverOfSize(key, romm::CoverSize::Tile, romm::CoverSize::Tile).empty();
}

// A cover's bytes, from the drive if any part of the console kept them, else
// from the server. Not saved here: the large cover is the game page's to keep.
std::vector<uint8_t> bytesOf(const std::string& path, const Fetch& fetch) {
    std::vector<uint8_t> b = covercache::read(path);
    if (b.empty() && fetch) b = fetch(path);
    return b;
}

// Made from the large cover, shrunk into kTileWidth x kTileHeight with its
// shape kept, never enlarged. The small cover when the large one will not do
// (#376's rule, image.cpp), as it is.
std::vector<uint8_t> make(const std::string& tile, const Fetch& fetch) {
    std::vector<uint8_t> rgba;
    int w = 0, h = 0;
    const std::string big = romm::coverOfSize(tile, romm::CoverSize::Tile, romm::CoverSize::Big);
    std::vector<uint8_t> in = bytesOf(big, fetch);
    if (in.empty() || !ui::decodeImage(in, rgba, w, h) || w <= 0 || h <= 0) {
        std::vector<uint8_t> small = bytesOf(
            romm::coverOfSize(tile, romm::CoverSize::Tile, romm::CoverSize::Small), fetch);
        if (small.empty()) return {};
        covercache::write(tile, small);
        return small;
    }
    const float scale = std::min({1.0f, static_cast<float>(kTileWidth) / static_cast<float>(w),
                                  static_cast<float>(kTileHeight) / static_cast<float>(h)});
    unsigned uw = static_cast<unsigned>(w), uh = static_cast<unsigned>(h);
    if (scale < 1.0f)
        ui::resizeRGBA(rgba, uw, uh,
                       std::max(1u, static_cast<unsigned>(std::lround(static_cast<float>(w) * scale))),
                       std::max(1u, static_cast<unsigned>(std::lround(static_cast<float>(h) * scale))));
    std::vector<uint8_t> out;
    if (!ui::encodeJPEG(rgba, uw, uh, kQuality, out)) return {};
    covercache::write(tile, out);
    return out;
}

}  // namespace

std::string tileFor(const std::string& small, const std::string& large) {
    std::string t = romm::coverOfSize(large, romm::CoverSize::Big, romm::CoverSize::Tile);
    if (!t.empty()) return t;
    return small.empty() ? large : small;
}

std::string standInKey(const std::string& small) {
    if (romm::coverOfSize(small, romm::CoverSize::Small, romm::CoverSize::Small).empty())
        return {};
    return kStandIn + small;
}

bool owns(const std::string& key) { return isTile(key) || key.rfind(kStandIn, 0) == 0; }

std::vector<uint8_t> load(const std::string& key, const Fetch& fetch) {
    if (key.rfind(kStandIn, 0) == 0) return covercache::read(key.substr(kStandIn.size()));
    if (!isTile(key)) return {};
    std::vector<uint8_t> have = covercache::read(key);
    if (!have.empty()) return have;
    return make(key, fetch);
}

// --- Fetched ahead -----------------------------------------------------------

Ahead::~Ahead() { stop(); }

void Ahead::start(Fetch fetch) {
    if (worker_.joinable()) return;
    fetch_ = std::move(fetch);
    stopping_ = false;
    worker_ = std::thread([this] { run(); });
}

void Ahead::stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopping_ = true;
    }
    cv_.notify_all();
    if (worker_.joinable()) worker_.join();
}

void Ahead::offer(std::vector<std::string> keys) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        keys_ = std::move(keys);
        next_ = 0;
        count_.left = static_cast<int>(keys_.size());
    }
    cv_.notify_all();
}

void Ahead::hold(bool held) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (held_ == held) return;
        held_ = held;
    }
    if (!held) cv_.notify_all();
}

Ahead::Count Ahead::count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return count_;
}

void Ahead::run() {
    int failedInARow = 0;
    Uint64 passStart = 0;
    for (;;) {
        std::string key;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] { return stopping_ || (!held_ && next_ < keys_.size()); });
            if (stopping_) return;
            if (next_ == 0) passStart = SDL_GetTicks();
            key = keys_[next_++];
            count_.left = static_cast<int>(keys_.size() - next_);
        }
        bool had = false, made = false;
        if (isTile(key)) {
            had = covercache::has(key);
            if (!had) made = !make(key, fetch_).empty();
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (had) {
            ++count_.had;
        } else if (made) {
            ++count_.made;
            failedInARow = 0;
        } else {
            ++count_.failed;
            // THE SERVER GONE: every one after would wait out a timeout.
            // The pass stops until the library offers the list again.
            if (++failedInARow >= 20) {
                std::fprintf(stderr, "[covers] ahead: 20 failed in a row; stopped\n");
                next_ = keys_.size();
                count_.left = 0;
                failedInARow = 0;
            }
        }
        if (next_ == keys_.size() && !keys_.empty())
            std::fprintf(stderr, "[covers] ahead: %d made, %d already here, %d failed, in %.1f s\n",
                         count_.made, count_.had, count_.failed,
                         static_cast<double>(SDL_GetTicks() - passStart) / 1000.0);
    }
}

}  // namespace covertiles

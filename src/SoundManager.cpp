#include "SoundManager.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <utility>

namespace fs = std::filesystem;

namespace {
constexpr double PI = 3.14159265358979323846;

uint64_t nowMs() {
    using namespace std::chrono;
    return static_cast<uint64_t>(
        duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}

void writeLE16(std::ofstream& out, uint16_t val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(val));
}

void writeLE32(std::ofstream& out, uint32_t val) {
    out.write(reinterpret_cast<const char*>(&val), sizeof(val));
}

// Doc file wav vao bo nho va nhan am luong (vol 0..1000). Chinh duoc PCM 16-bit va 8-bit.
std::vector<char> loadWavScaled(const std::string& path, int vol) {
    std::vector<char> w;
    std::ifstream f(path, std::ios::binary);
    if (!f) return w;
    w.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (w.size() < 44 || std::memcmp(w.data(), "RIFF", 4) != 0 || std::memcmp(w.data() + 8, "WAVE", 4) != 0)
        return std::vector<char>();

    if (vol < 0) vol = 0;
    if (vol > 1000) vol = 1000;
    double k = vol / 1000.0;
    double gain = k * k;

    uint16_t fmt = 0, bits = 0;
    size_t pos = 12;
    while (pos + 8 <= w.size()) {
        uint32_t size;
        std::memcpy(&size, w.data() + pos + 4, 4);
        if (std::memcmp(w.data() + pos, "fmt ", 4) == 0 && pos + 24 <= w.size()) {
            std::memcpy(&fmt, w.data() + pos + 8, 2);
            std::memcpy(&bits, w.data() + pos + 22, 2);
        } else if (std::memcmp(w.data() + pos, "data", 4) == 0) {
            size_t begin = pos + 8;
            size_t end = std::min(w.size(), begin + static_cast<size_t>(size));
            bool pcm = (fmt == 1 || fmt == 0xFFFE);
            if (pcm && bits == 16) {
                for (size_t i = begin; i + 1 < end; i += 2) {
                    int16_t s;
                    std::memcpy(&s, w.data() + i, 2);
                    s = static_cast<int16_t>(s * gain);
                    std::memcpy(w.data() + i, &s, 2);
                }
            } else if (fmt == 1 && bits == 8) {
                for (size_t i = begin; i < end; ++i) {
                    int s = static_cast<unsigned char>(w[i]) - 128;
                    w[i] = static_cast<char>(128 + static_cast<int>(s * gain));
                }
            }
            return w;
        }
        pos += 8 + static_cast<size_t>(size) + (size & 1);
    }
    return w;
}
} // namespace

SoundManager::SoundManager() = default;

SoundManager::~SoundManager() {
    stopBGM();
    std::lock_guard<std::mutex> lk(bgmMtx_);
    wavCache_.clear();
}

const SoundManager::WavBuffer* SoundManager::getCachedWav(const std::string& path) {
    if (path.empty()) return nullptr;

    std::lock_guard<std::mutex> lk(bgmMtx_);

    auto it = wavCache_.find(path);
    if (it != wavCache_.end() && !it->second.empty()) {
        return &it->second;
    }

    std::error_code ec;
    if (!fs::exists(path, ec)) return nullptr;

    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return nullptr;

    const auto size = in.tellg();
    if (size <= 0) return nullptr;

    WavBuffer buf(static_cast<size_t>(size));
    in.seekg(0, std::ios::beg);
    if (!in.read(reinterpret_cast<char*>(buf.data()), size)) {
        return nullptr;
    }

    auto [insertedIt, _] = wavCache_.insert_or_assign(path, std::move(buf));
    return &insertedIt->second;
}

uint64_t SoundManager::estimateWavDurationMs(const WavBuffer& buf) const {
    if (buf.size() < 44) return 220;

    uint32_t byteRate =
        static_cast<uint32_t>(buf[28]) |
        (static_cast<uint32_t>(buf[29]) << 8) |
        (static_cast<uint32_t>(buf[30]) << 16) |
        (static_cast<uint32_t>(buf[31]) << 24);

    if (byteRate == 0) return 220;

    uint32_t dataBytes = static_cast<uint32_t>(buf.size() - 44);
    uint64_t ms = (static_cast<uint64_t>(dataBytes) * 1000ULL) / byteRate;
    return ms > 20 ? ms : 220;
}

void SoundManager::playBufferAsync(const WavBuffer* buf, bool loop) const {
    if (!buf || buf->empty()) return;

    DWORD flags = SND_MEMORY | SND_ASYNC | SND_NODEFAULT;
    if (loop) {
        flags |= SND_LOOP;
    }
    PlaySoundA(reinterpret_cast<LPCSTR>(buf->data()), nullptr, flags);
}

void SoundManager::writeToneWav(const std::string& path, int freqHz, int durationMs, double amplitude) {
    const int sampleRate = 44100;
    const int numChannels = 1;
    const int bitsPerSample = 16;
    const int numSamples = (sampleRate * durationMs) / 1000;
    const int byteRate = sampleRate * numChannels * (bitsPerSample / 8);
    const int blockAlign = numChannels * (bitsPerSample / 8);
    const int dataSize = numSamples * blockAlign;

    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) return;

    out.write("RIFF", 4);
    writeLE32(out, static_cast<uint32_t>(36 + dataSize));
    out.write("WAVE", 4);

    out.write("fmt ", 4);
    writeLE32(out, 16);
    writeLE16(out, 1);
    writeLE16(out, static_cast<uint16_t>(numChannels));
    writeLE32(out, static_cast<uint32_t>(sampleRate));
    writeLE32(out, static_cast<uint32_t>(byteRate));
    writeLE16(out, static_cast<uint16_t>(blockAlign));
    writeLE16(out, static_cast<uint16_t>(bitsPerSample));

    out.write("data", 4);
    writeLE32(out, static_cast<uint32_t>(dataSize));

    for (int i = 0; i < numSamples; ++i) {
        double t = static_cast<double>(i) / sampleRate;
        double env = 1.0;
        int fadeSamples = std::min(numSamples / 5, sampleRate / 50);
        if (i > numSamples - fadeSamples && fadeSamples > 0) {
            env = static_cast<double>(numSamples - i) / fadeSamples;
        }
        double sample = amplitude * env * std::sin(2.0 * PI * freqHz * t);
        int16_t pcm = static_cast<int16_t>(sample * 32767.0);
        writeLE16(out, static_cast<uint16_t>(pcm));
    }
}

void SoundManager::ensureSampleWavsExist() {
    std::error_code ec;
    fs::create_directories(audioDir_, ec);

    auto makeIfMissing = [&](const std::string& filename, int freq, int ms, double amp) -> std::string {
        std::string fullPath = (fs::path(audioDir_) / filename).string();
        if (!fs::exists(fullPath, ec)) {
            writeToneWav(fullPath, freq, ms, amp);
        }
        getCachedWav(fullPath);
        return fullPath;
    };

    sfxPaths_[SoundEffect::Move]        = makeIfMissing("move.wav", 330, 35, 0.15);
    sfxPaths_[SoundEffect::Rotate]      = makeIfMissing("rotate.wav", 520, 45, 0.18);
    sfxPaths_[SoundEffect::SoftDrop]    = makeIfMissing("soft_drop.wav", 240, 30, 0.14);
    sfxPaths_[SoundEffect::HardDrop]    = makeIfMissing("hard_drop.wav", 180, 75, 0.25);
    sfxPaths_[SoundEffect::LineClear]   = makeIfMissing("line_clear.wav", 660, 110, 0.25);
    sfxPaths_[SoundEffect::TetrisClear] = makeIfMissing("tetris.wav", 880, 180, 0.30);
    sfxPaths_[SoundEffect::GameOver]    = makeIfMissing("game_over.wav", 150, 320, 0.28);

    std::string bgmPath = (fs::path(audioDir_) / "bgm.wav").string();
    if (!fs::exists(bgmPath, ec)) {
        writeToneWav(bgmPath, 440, 220, 0.12);
    }
    getCachedWav(bgmPath);
}

bool SoundManager::init(const std::string& audioDir) {
    audioDir_ = audioDir;
    ensureSampleWavsExist();
    bgmLoaded_ = true;
    return true;
}

void SoundManager::applyBGMVolume() {
    if (muted_ || bgmVolume_ <= 0) {
        bgmPaused_.store(true);
        bgmPlaying_ = false;
        PlaySoundA(nullptr, nullptr, 0);
    } else if (bgmRunning_.load()) {
        bgmPaused_.store(false);
        bgmPlaying_ = true;
    }
}

void SoundManager::rebuildBGMData() {
    std::string pathCopy;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        pathCopy = bgmPath_;
    }
    if (pathCopy.empty()) {
        std::error_code ec;
        std::string defaultBgm = (fs::path(audioDir_) / "bgm.wav").string();
        if (fs::exists(defaultBgm, ec)) {
            pathCopy = defaultBgm;
        }
    }
    bgmData_ = pathCopy.empty() ? std::vector<char>{} : loadWavScaled(pathCopy, bgmVolume_);
}

void SoundManager::rebuildSfxData() {
    sfxData_.clear();
    for (const auto& [sfx, path] : sfxPaths_) {
        if (!path.empty()) {
            sfxData_[sfx] = loadWavScaled(path, sfxVolume_);
        }
    }
}

void SoundManager::setBGMVolume(int volume0To1000) {
    if (volume0To1000 < 0) volume0To1000 = 0;
    if (volume0To1000 > 1000) volume0To1000 = 1000;
    bgmVolume_ = volume0To1000;
    rebuildBGMData();
    applyBGMVolume();
}

void SoundManager::setSfxVolume(int volume0To1000) {
    if (volume0To1000 < 0) volume0To1000 = 0;
    if (volume0To1000 > 1000) volume0To1000 = 1000;
    sfxVolume_ = volume0To1000;
    rebuildSfxData();
}

void SoundManager::previewBGM() {
    if (muted_ || bgmVolume_ <= 0) return;
    if (bgmData_.empty()) {
        rebuildBGMData();
    }
    if (bgmData_.empty()) return;
    PlaySoundA(bgmData_.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

bool SoundManager::playBGM(const std::string& filePath, bool loop) {
    stopBGM();

    const WavBuffer* buf = getCachedWav(filePath);
    if (!buf || buf->empty()) {
        return false;
    }

    bool changed;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        changed = (bgmPath_ != filePath);
        bgmPath_ = filePath;
        bgmLoop_ = loop;
        lastBgmPlayMs_ = 0;
    }
    if (changed || bgmData_.empty()) {
        rebuildBGMData();
    }

    bgmRunning_.store(true);
    const bool shouldPause = (muted_ || bgmVolume_ <= 0);
    bgmPaused_.store(shouldPause);
    bgmPlaying_ = !shouldPause;

    if (bgmPlaying_) {
        playBGMTick();
    }
    return true;
}

void SoundManager::playBGMTick() {
    if (muted_ || bgmPaused_.load() || !bgmRunning_.load() || bgmVolume_ <= 0) return;

    const uint64_t t = nowMs();
    if (t < sfxUntilMs_.load()) return;

    std::string curPath;
    bool curLoop = true;
    uint64_t lastPlay = 0;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        curPath = bgmPath_;
        curLoop = bgmLoop_;
        lastPlay = lastBgmPlayMs_;
    }

    const WavBuffer* buf = getCachedWav(curPath);
    if (!buf || buf->empty()) return;

    const uint64_t durationMs = estimateWavDurationMs(*buf);
    if (lastPlay != 0 && (t - lastPlay) < durationMs) {
        return;
    }

    if (!curLoop && lastPlay != 0) {
        bgmPlaying_ = false;
        return;
    }

    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        lastBgmPlayMs_ = t;
    }
    bgmPlaying_ = true;
    playBufferAsync(buf, false);
}

void SoundManager::stopBGM() {
    bgmRunning_.store(false);
    bgmPaused_.store(false);
    bgmPlaying_ = false;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        lastBgmPlayMs_ = 0;
    }
    PlaySoundA(nullptr, nullptr, 0);
    if (bgmThread_.joinable()) {
        bgmThread_.join();
    }
}

void SoundManager::pauseBGM() {
    if (bgmRunning_.load() && !bgmPaused_.load()) {
        bgmPaused_.store(true);
        bgmPlaying_ = false;
        PlaySoundA(nullptr, nullptr, 0);
    }
}

void SoundManager::resumeBGM() {
    if (bgmRunning_.load() && bgmPaused_.load() && !muted_ && bgmVolume_ > 0) {
        bgmPaused_.store(false);
        bgmPlaying_ = true;
        {
            std::lock_guard<std::mutex> lk(bgmMtx_);
            lastBgmPlayMs_ = 0;
        }
        playBGMTick();
    }
}

void SoundManager::playSFX(SoundEffect sfx) {
    if (muted_ || sfxVolume_ <= 0) return;

    auto it = sfxPaths_.find(sfx);
    if (it == sfxPaths_.end()) return;

    const uint64_t t = nowMs();

    if (sfx == SoundEffect::Move) {
        if (t - lastMoveSfxMs_ < 45) return;
        lastMoveSfxMs_ = t;
    } else if (sfx == SoundEffect::Rotate) {
        if (t - lastRotateSfxMs_ < 55) return;
        lastRotateSfxMs_ = t;
    } else if (sfx == SoundEffect::SoftDrop) {
        if (t - lastSoftDropSfxMs_ < 45) return;
        lastSoftDropSfxMs_ = t;
    }

    const WavBuffer* buf = getCachedWav(it->second);
    if (!buf || buf->empty()) return;

    uint64_t duration = 120;
    switch (sfx) {
        case SoundEffect::Move:        duration = 40;  break;
        case SoundEffect::Rotate:      duration = 50;  break;
        case SoundEffect::SoftDrop:    duration = 35;  break;
        case SoundEffect::HardDrop:    duration = 80;  break;
        case SoundEffect::LineClear:   duration = 120; break;
        case SoundEffect::TetrisClear: duration = 190; break;
        case SoundEffect::GameOver:    duration = 320; break;
    }

    sfxUntilMs_.store(t + duration);
    playBufferAsync(buf, false);
}

void SoundManager::setMuted(bool mute) {
    muted_ = mute;
    if (muted_) {
        pauseBGM();
        PlaySoundA(nullptr, nullptr, 0);
    } else {
        resumeBGM();
    }
}

bool SoundManager::isMuted() const {
    return muted_;
}

void SoundManager::toggleMute() {
    setMuted(!muted_);
}
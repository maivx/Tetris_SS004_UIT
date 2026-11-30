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
#include <iterator>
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

// Doc raw WAV tu dia vao cache
std::vector<char> readRawWav(const std::string& path) {
    std::vector<char> w;
    std::ifstream f(path, std::ios::binary);
    if (!f) return w;
    w.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (w.size() < 44 || std::memcmp(w.data(), "RIFF", 4) != 0 || std::memcmp(w.data() + 8, "WAVE", 4) != 0) {
        return std::vector<char>();
    }
    return w;
}

// Nhan am luong (vol 0..1000) tren du lieu WAV da co trong bo nho
std::vector<char> scaleWavBuffer(const std::vector<char>& raw, int vol) {
    if (raw.empty()) return std::vector<char>();
    std::vector<char> w = raw;

    if (vol < 0) vol = 0;
    if (vol > 1000) vol = 1000;
    const double k = vol / 1000.0;
    const double gain = k * k;

    uint16_t fmt = 0, bits = 0;
    size_t pos = 12;
    while (pos + 8 <= w.size()) {
        uint32_t size = 0;
        std::memcpy(&size, w.data() + pos + 4, 4);
        if (std::memcmp(w.data() + pos, "fmt ", 4) == 0 && pos + 24 <= w.size()) {
            std::memcpy(&fmt, w.data() + pos + 8, 2);
            std::memcpy(&bits, w.data() + pos + 22, 2);
        } else if (std::memcmp(w.data() + pos, "data", 4) == 0) {
            const size_t begin = pos + 8;
            const size_t end = std::min(w.size(), begin + static_cast<size_t>(size));
            const bool pcm = (fmt == 1 || fmt == 0xFFFE);
            if (pcm && bits == 16) {
                for (size_t i = begin; i + 1 < end; i += 2) {
                    int16_t s = 0;
                    std::memcpy(&s, w.data() + i, 2);
                    double scaled = static_cast<double>(s) * gain;
                    scaled = std::clamp(scaled, -32768.0, 32767.0);
                    s = static_cast<int16_t>(scaled);
                    std::memcpy(w.data() + i, &s, 2);
                }
            } else if (fmt == 1 && bits == 8) {
                for (size_t i = begin; i < end; ++i) {
                    const int s = static_cast<unsigned char>(w[i]) - 128;
                    const int scaled = std::clamp(128 + static_cast<int>(s * gain), 0, 255);
                    w[i] = static_cast<char>(scaled);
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
    bgmData_.clear();
    sfxData_.clear();
}

const SoundManager::WavBuffer* SoundManager::getScaledWav(const std::string& path, int volume0To1000) {
    if (path.empty()) return nullptr;

    std::lock_guard<std::mutex> lk(bgmMtx_);
    auto it = wavCache_.find(path);
    if (it == wavCache_.end() || it->second.empty()) {
        std::error_code ec;
        if (!fs::exists(path, ec)) return nullptr;
        WavBuffer loaded = readRawWav(path);
        if (loaded.empty()) return nullptr;
        auto [inserted, _] = wavCache_.insert_or_assign(path, std::move(loaded));
        it = inserted;
    }

    // Tra ve con tro tam thoi chi hop le khi duoc su dung ngay hoac copy vao buffer rieng
    static thread_local WavBuffer tempScaled;
    tempScaled = scaleWavBuffer(it->second, volume0To1000);
    return tempScaled.empty() ? nullptr : &tempScaled;
}

uint64_t SoundManager::estimateWavDurationMs(const WavBuffer& buf) const {
    if (buf.size() < 44) return 220;

    const uint32_t byteRate =
        static_cast<uint32_t>(static_cast<uint8_t>(buf[28])) |
        (static_cast<uint32_t>(static_cast<uint8_t>(buf[29])) << 8) |
        (static_cast<uint32_t>(static_cast<uint8_t>(buf[30])) << 16) |
        (static_cast<uint32_t>(static_cast<uint8_t>(buf[31])) << 24);

    if (byteRate == 0) return 220;

    const uint32_t dataBytes = static_cast<uint32_t>(buf.size() - 44);
    const uint64_t ms = (static_cast<uint64_t>(dataBytes) * 1000ULL) / byteRate;
    return ms > 20 ? ms : 220;
}

void SoundManager::playBufferAsync(const WavBuffer* buf, bool loop) const {
    if (!buf || buf->empty()) return;

    DWORD flags = SND_MEMORY | SND_ASYNC | SND_NODEFAULT;
    if (loop) {
        flags |= SND_LOOP;
    }
    PlaySoundA(buf->data(), nullptr, flags);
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
        const double t = static_cast<double>(i) / sampleRate;
        double env = 1.0;
        const int fadeSamples = std::min(numSamples / 5, sampleRate / 50);
        if (i > numSamples - fadeSamples && fadeSamples > 0) {
            env = static_cast<double>(numSamples - i) / fadeSamples;
        }
        const double sample = amplitude * env * std::sin(2.0 * PI * freqHz * t);
        const int16_t pcm = static_cast<int16_t>(sample * 32767.0);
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
        std::lock_guard<std::mutex> lk(bgmMtx_);
        if (wavCache_.find(fullPath) == wavCache_.end()) {
            WavBuffer raw = readRawWav(fullPath);
            if (!raw.empty()) {
                wavCache_.emplace(fullPath, std::move(raw));
            }
        }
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
    std::lock_guard<std::mutex> lk(bgmMtx_);
    if (bgmPath_.empty()) {
        bgmPath_ = bgmPath;
    }
    if (wavCache_.find(bgmPath) == wavCache_.end()) {
        WavBuffer raw = readRawWav(bgmPath);
        if (!raw.empty()) {
            wavCache_.emplace(bgmPath, std::move(raw));
        }
    }
}

void SoundManager::rebuildSfxData() {
    std::lock_guard<std::mutex> lk(bgmMtx_);
    sfxData_.clear();
    for (const auto& [sfx, path] : sfxPaths_) {
        auto it = wavCache_.find(path);
        if (it != wavCache_.end() && !it->second.empty()) {
            sfxData_[sfx] = scaleWavBuffer(it->second, sfxVolume_);
        } else {
            WavBuffer raw = readRawWav(path);
            if (!raw.empty()) {
                auto [ins, _] = wavCache_.insert_or_assign(path, std::move(raw));
                sfxData_[sfx] = scaleWavBuffer(ins->second, sfxVolume_);
            }
        }
    }
}

void SoundManager::rebuildBGMData() {
    std::lock_guard<std::mutex> lk(bgmMtx_);
    if (bgmPath_.empty()) return;
    auto it = wavCache_.find(bgmPath_);
    if (it == wavCache_.end() || it->second.empty()) {
        WavBuffer raw = readRawWav(bgmPath_);
        if (raw.empty()) {
            bgmData_.clear();
            return;
        }
        auto [ins, _] = wavCache_.insert_or_assign(bgmPath_, std::move(raw));
        it = ins;
    }
    bgmData_ = scaleWavBuffer(it->second, bgmVolume_);
}

bool SoundManager::init(const std::string& audioDir) {
    audioDir_ = audioDir;
    ensureSampleWavsExist();
    rebuildSfxData();
    rebuildBGMData();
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

void SoundManager::setBGMVolume(int volume0To1000) {
    bgmVolume_ = std::clamp(volume0To1000, 0, 1000);
    rebuildBGMData();
    applyBGMVolume();
}

void SoundManager::setSfxVolume(int volume0To1000) {
    sfxVolume_ = std::clamp(volume0To1000, 0, 1000);
    rebuildSfxData();
}

void SoundManager::previewBGM() {
    if (muted_ || bgmVolume_ <= 0) return;
    std::lock_guard<std::mutex> lk(bgmMtx_);
    if (bgmData_.empty()) return;
    PlaySoundA(bgmData_.data(), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

bool SoundManager::playBGM(const std::string& filePath, bool loop) {
    stopBGM();

    bool pathChanged = false;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        pathChanged = (bgmPath_ != filePath);
        bgmPath_ = filePath;
        bgmLoop_ = loop;
        lastBgmPlayMs_ = 0;
        if (wavCache_.find(filePath) == wavCache_.end()) {
            WavBuffer raw = readRawWav(filePath);
            if (!raw.empty()) {
                wavCache_.emplace(filePath, std::move(raw));
            }
        }
    }

    if (pathChanged || bgmData_.empty()) {
        rebuildBGMData();
    }

    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        if (bgmData_.empty()) {
            return false;
        }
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

    WavBuffer localBuf;
    bool curLoop = true;
    uint64_t lastPlay = 0;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        if (bgmData_.empty()) return;
        localBuf = bgmData_;
        curLoop = bgmLoop_;
        lastPlay = lastBgmPlayMs_;
    }

    const uint64_t durationMs = estimateWavDurationMs(localBuf);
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
    playBufferAsync(&localBuf, false);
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

    WavBuffer localBuf;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        auto it = sfxData_.find(sfx);
        if (it == sfxData_.end() || it->second.empty()) return;
        localBuf = it->second;
    }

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
    playBufferAsync(&localBuf, false);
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
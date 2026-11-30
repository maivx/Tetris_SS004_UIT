#include "SoundManager.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>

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
} // namespace

SoundManager::SoundManager() = default;

SoundManager::~SoundManager() {
    stopBGM();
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
}

bool SoundManager::init(const std::string& audioDir) {
    audioDir_ = audioDir;
    ensureSampleWavsExist();
    return true;
}

void SoundManager::applyBGMVolume() {
    if (muted_ || bgmVolume_ <= 0) {
        bgmPaused_ = true;
        PlaySoundA(nullptr, nullptr, 0);
    } else if (bgmRunning_) {
        bgmPaused_ = false;
    }
}

void SoundManager::setBGMVolume(int volume0To1000) {
    if (volume0To1000 < 0) volume0To1000 = 0;
    if (volume0To1000 > 1000) volume0To1000 = 1000;
    bgmVolume_ = volume0To1000;
    applyBGMVolume();
}

bool SoundManager::playBGM(const std::string& filePath, bool loop) {
    stopBGM();

    std::error_code ec;
    if (!fs::exists(filePath, ec)) {
        return false;
    }

    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        bgmPath_ = filePath;
        bgmLoop_ = loop;
    }

    bgmRunning_ = true;
    bgmPaused_ = (muted_ || bgmVolume_ <= 0);
    bgmPlaying_ = !bgmPaused_;
    return true;
}

void SoundManager::playBGMTick() {
    if (muted_ || bgmPaused_ || !bgmRunning_ || bgmVolume_ <= 0) return;
    if (nowMs() < sfxUntilMs_.load()) return;

    std::string curPath;
    {
        std::lock_guard<std::mutex> lk(bgmMtx_);
        curPath = bgmPath_;
    }
    if (curPath.empty()) return;

    PlaySoundA(curPath.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
}

void SoundManager::stopBGM() {
    bgmRunning_ = false;
    bgmPaused_ = false;
    bgmPlaying_ = false;
    PlaySoundA(nullptr, nullptr, 0);
    if (bgmThread_.joinable()) {
        bgmThread_.join();
    }
}

void SoundManager::pauseBGM() {
    if (bgmRunning_ && !bgmPaused_) {
        bgmPaused_ = true;
        bgmPlaying_ = false;
        PlaySoundA(nullptr, nullptr, 0);
    }
}

void SoundManager::resumeBGM() {
    if (bgmRunning_ && bgmPaused_ && !muted_ && bgmVolume_ > 0) {
        bgmPaused_ = false;
        bgmPlaying_ = true;
    }
}

void SoundManager::playSFX(SoundEffect sfx) {
    if (muted_) return;

    auto it = sfxPaths_.find(sfx);
    if (it == sfxPaths_.end()) return;

    std::error_code ec;
    if (!fs::exists(it->second, ec)) return;

    uint64_t duration = 120;
    switch (sfx) {
        case SoundEffect::Move:        duration = 50;  break;
        case SoundEffect::Rotate:      duration = 60;  break;
        case SoundEffect::SoftDrop:    duration = 45;  break;
        case SoundEffect::HardDrop:    duration = 90;  break;
        case SoundEffect::LineClear:   duration = 130; break;
        case SoundEffect::TetrisClear: duration = 200; break;
        case SoundEffect::GameOver:    duration = 350; break;
    }

    sfxUntilMs_.store(nowMs() + duration);
    PlaySoundA(nullptr, nullptr, 0);
    PlaySoundA(it->second.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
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
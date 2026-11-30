#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

enum class SoundEffect {
    Move,
    Rotate,
    SoftDrop,
    HardDrop,
    LineClear,
    TetrisClear,
    GameOver
};

class SoundManager {
public:
    SoundManager();
    ~SoundManager();

    bool init(const std::string& audioDir = "assets/audio");

    bool playBGM(const std::string& filePath, bool loop = true);
    void playBGMTick();
    void stopBGM();
    void pauseBGM();
    void resumeBGM();

    void playSFX(SoundEffect sfx);

    void setMuted(bool mute);
    bool isMuted() const;
    void toggleMute();

    void setBGMVolume(int volume0To1000);

private:
    using WavBuffer = std::vector<uint8_t>;

    std::string audioDir_;
    std::string bgmAlias_ = "tetris_bgm";
    bool bgmLoaded_ = false;
    bool bgmPlaying_ = false;
    bool muted_ = false;
    int bgmVolume_ = 350;

    std::atomic<bool> bgmRunning_{false};
    std::atomic<bool> bgmPaused_{false};
    std::atomic<uint64_t> sfxUntilMs_{0};
    bool bgmLoop_{true};
    std::string bgmPath_;
    uint64_t lastBgmPlayMs_ = 0;
    uint64_t lastMoveSfxMs_ = 0;
    uint64_t lastRotateSfxMs_ = 0;
    uint64_t lastSoftDropSfxMs_ = 0;

    std::mutex bgmMtx_;
    std::thread bgmThread_;

    std::unordered_map<SoundEffect, std::string> sfxPaths_;
    std::unordered_map<std::string, WavBuffer> wavCache_;

    void ensureSampleWavsExist();
    void writeToneWav(const std::string& path, int freqHz, int durationMs, double amplitude = 0.25);
    void applyBGMVolume();
    const WavBuffer* getCachedWav(const std::string& path);
    uint64_t estimateWavDurationMs(const WavBuffer& buf) const;
    void playBufferAsync(const WavBuffer* buf, bool loop) const;
};
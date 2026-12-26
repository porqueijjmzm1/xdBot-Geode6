#pragma once

#include "render_settings.hpp"

#include <Geode/Result.hpp>
#include <filesystem>
#include <string>
#include <vector>

// The original bridge talked to the `eclipse.ffmpeg-api` mod through Geode 4 events.
// Geode 6 replaced that event system, and the Geode 6 version of ffmpeg-api's event
// interface isn't available to this port, so the bridge is stubbed out.
// Windows renders through ffmpeg.exe instead (see Renderer::shouldUseAPI).

namespace ffmpeg::events {

class Recorder {
public:
    bool isValid() const { return false; }

    geode::Result<> init(RenderSettings const&) {
        return geode::Err("FFmpeg API is not supported in this build");
    }

    void stop() {}

    geode::Result<> writeFrame(std::vector<uint8_t> const&) {
        return geode::Err("FFmpeg API is not supported in this build");
    }

    static std::vector<std::string> getAvailableCodecs() { return {}; }
};

class AudioMixer {
public:
    AudioMixer() = delete;

    static geode::Result<> mixVideoAudio(std::filesystem::path const&, std::filesystem::path const&, std::filesystem::path const&) {
        return geode::Err("FFmpeg API is not supported in this build");
    }

    static geode::Result<> mixVideoRaw(std::filesystem::path const&, std::vector<float> const&, std::filesystem::path const&) {
        return geode::Err("FFmpeg API is not supported in this build");
    }
};

}

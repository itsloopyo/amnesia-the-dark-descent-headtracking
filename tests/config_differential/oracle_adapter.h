#pragma once

// The oracle: the config reader and startup code of the dev pre-release (4e78380), the only
// published build, compiled from oracle/ with the core sources they included at its pin
// (660b1f8). Two libraries build it, each with its namespaces renamed at compile time so it links
// beside the current core: the reader, and the hotkey registration of that build's
// Mod::RegisterHotkeys against the chord guards of its pin. This header names no core type, so
// the test includes it without the renaming.

#include <array>
#include <string>
#include <vector>

namespace amnesia_oracle_view {

struct OracleConfig {
    int udpPort;
    float yawSens, pitchSens, rollSens;
    bool invertYaw, invertPitch, invertRoll;
    float localSmoothing, remoteSmoothing;
    bool positionEnabled;
    float posSensX, posSensY, posSensZ;
    float limitX, limitY, limitZ, limitZBack;
    bool invertPosX, invertPosY, invertPosZ;
    int toggleKey, trackingModeKey;
    bool autoEnable;
};

// Config::Load on `path` into a default-constructed Config, as the dev build's Mod::LoadConfig
// ran it. `loaded` says whether it found a file; without one the build kept the defaults.
OracleConfig RunOracle(const std::string& path, bool& loaded);

// Which actions a key press fires, for every key a binding can name (0x01-0xFE) under every set
// of held modifiers. Entry (vk - kFirstKey) * kHeldStates + held counts the toggle and cycle
// actions fired, in that order. held: 1 Ctrl, 2 Shift, 4 Alt.
constexpr int kFirstKey = 0x01;
constexpr int kLastKey = 0xFE;
constexpr int kHeldStates = 8;
using FireTable = std::vector<std::array<int, 2>>;

// The dev build's Mod::RegisterHotkeys run on the two codes, pressing each key under each held
// set.
FireTable OracleFires(int toggleKey, int trackingModeKey);

}  // namespace amnesia_oracle_view

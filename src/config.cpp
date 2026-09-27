#include "config.h"

#include "legacy_config/legacy_config.h"

namespace AmnesiaHT {

bool Config::Load(const char* path) {
    legacy::Config c;
    if (legacy::Read(path, c) == legacy::ReadStatus::Absent) return false;

    udpPort = c.udpPort;
    yawSens = c.yawSens;
    pitchSens = c.pitchSens;
    rollSens = c.rollSens;
    invertYaw = c.invertYaw;
    invertPitch = c.invertPitch;
    invertRoll = c.invertRoll;
    localSmoothing = c.localSmoothing;
    remoteSmoothing = c.remoteSmoothing;
    positionEnabled = c.positionEnabled;
    posSensX = c.posSensX;
    posSensY = c.posSensY;
    posSensZ = c.posSensZ;
    limitX = c.limitX;
    limitY = c.limitY;
    limitZ = c.limitZ;
    limitZBack = c.limitZBack;
    invertPosX = c.invertPosX;
    invertPosY = c.invertPosY;
    invertPosZ = c.invertPosZ;
    toggleKey = c.toggleKey;
    trackingModeKey = c.trackingModeKey;
    autoEnable = c.autoEnable;
    return true;
}

}  // namespace AmnesiaHT

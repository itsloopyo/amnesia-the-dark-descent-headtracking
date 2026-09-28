#include "config.h"

#include <string>
#include <utility>
#include <vector>

#include "legacy_config/legacy_config.h"

#include "cameraunlock/config/head_tracking_config_table.h"
#include "cameraunlock/input/key_bindings.h"
#include "cameraunlock/tracking/tracking_mode.h"

namespace AmnesiaHT {

namespace {

using cameraunlock::config::DroppedValue;
using cameraunlock::config::ImportResult;
using cameraunlock::config::LegacyClampToRange;
using cameraunlock::config::LegacyFiniteOrDefault;
using cameraunlock::config::LegacyFollowsDefaultsIni;
using cameraunlock::config::LegacyInput;
using cameraunlock::config::LegacyPoseShaping;
using cameraunlock::config::PoseShapingValue;
using cameraunlock::config::schema::Concept;
using cameraunlock::input::KeyBinding;
using cameraunlock::input::KeyModifiers;

// A legacy hotkey code and the Ctrl+Shift chord the dev build always registered beside it, as one
// key list: the code's binding (none for a code no hotkey can hold, N1 and N3), then the chord.
std::string KeyList(int vk, char letter, const char* key, std::vector<DroppedValue>& dropped) {
    const std::string code = cameraunlock::config::LegacyVirtualKeyToBindings(vk, "Hotkeys", key, dropped);
    const std::string chord = cameraunlock::input::FormatKeyBindings(
        std::vector<KeyBinding>{{KeyModifiers::kCtrl | KeyModifiers::kShift, letter}});
    return code.empty() ? chord : code + ", " + chord;
}

ImportResult Import(const LegacyInput& input, Config& out) {
    // The dev build opened the file by the ANSI path GetModuleFileNameA gave it, which is the
    // owner's ANSI form of the same path.
    legacy::Config c;
    const legacy::ReadStatus read = legacy::Read(input.ansi_path.c_str(), c);
    const legacy::Config shipped;

    std::vector<DroppedValue> dropped;
    std::vector<PoseShapingValue> shaping;

    // The dev build read the port with no range check and bound static_cast<uint16_t> of it. A
    // value outside 1-65535 imports as the nearest end of that range (N4).
    out.udp_port = LegacyClampToRange<Concept::UdpPort>(c.udpPort, "Network", "UDPPort", dropped);
    out.enable_on_startup = c.autoEnable;

    // [Position] Enabled chose only the startup mode: the cycle key reached every mode either way.
    const cameraunlock::TrackingModeChannels mode = cameraunlock::EncodeTrackingMode(
        c.positionEnabled ? cameraunlock::TrackingMode::RotationAndPosition
                          : cameraunlock::TrackingMode::RotationOnly);
    out.rotation_enabled = mode.rotation_enabled;
    out.position_enabled = mode.position_enabled;

    // The legacy reader already clamped both to [0, 1] and replaced a non-finite value.
    out.local_smoothing = c.localSmoothing;
    out.position.local_smoothing = c.localSmoothing;
    out.remote_smoothing = c.remoteSmoothing;
    out.position.remote_smoothing = c.remoteSmoothing;

    // The limits were read with no check at all. A non-finite one imports as its default (N2), and
    // one outside 0 to 10 as the nearest end of that range (N4). The old file had one vertical
    // limit, which the old runtime applied both ways.
    using LimitY = cameraunlock::config::schema::ConceptTraits<Concept::PositionLimitY>;
    using LimitYDown = cameraunlock::config::schema::ConceptTraits<Concept::PositionLimitYDown>;
    static_assert(LimitY::kMin == LimitYDown::kMin && LimitY::kMax == LimitYDown::kMax,
                  "LimitY fills both vertical rows, so they take one range");
    out.position.limit_x = LegacyClampToRange<Concept::PositionLimitX>(
        LegacyFiniteOrDefault(c.limitX, shipped.limitX, "Position", "LimitX", dropped), "Position", "LimitX", dropped);
    out.position.limit_y = LegacyClampToRange<Concept::PositionLimitY>(
        LegacyFiniteOrDefault(c.limitY, shipped.limitY, "Position", "LimitY", dropped), "Position", "LimitY", dropped);
    out.position.limit_y_down = out.position.limit_y;
    out.position.limit_z = LegacyClampToRange<Concept::PositionLimitZ>(
        LegacyFiniteOrDefault(c.limitZ, shipped.limitZ, "Position", "LimitZ", dropped), "Position", "LimitZ", dropped);
    out.position.limit_z_back = LegacyClampToRange<Concept::PositionLimitZBack>(
        LegacyFiniteOrDefault(c.limitZBack, shipped.limitZBack, "Position", "LimitZBack", dropped), "Position",
        "LimitZBack", dropped);

    // Every sensitivity and inversion shipped at identity, so nothing folds and a value the player
    // changed is dropped.
    LegacyPoseShaping(c.yawSens, shipped.yawSens, "Sensitivity", "YawMultiplier", shaping, dropped);
    LegacyPoseShaping(c.pitchSens, shipped.pitchSens, "Sensitivity", "PitchMultiplier", shaping, dropped);
    LegacyPoseShaping(c.rollSens, shipped.rollSens, "Sensitivity", "RollMultiplier", shaping, dropped);
    LegacyPoseShaping(c.invertYaw, shipped.invertYaw, "Sensitivity", "InvertYaw", shaping, dropped);
    LegacyPoseShaping(c.invertPitch, shipped.invertPitch, "Sensitivity", "InvertPitch", shaping, dropped);
    LegacyPoseShaping(c.invertRoll, shipped.invertRoll, "Sensitivity", "InvertRoll", shaping, dropped);
    LegacyPoseShaping(c.posSensX, shipped.posSensX, "Position", "SensitivityX", shaping, dropped);
    LegacyPoseShaping(c.posSensY, shipped.posSensY, "Position", "SensitivityY", shaping, dropped);
    LegacyPoseShaping(c.posSensZ, shipped.posSensZ, "Position", "SensitivityZ", shaping, dropped);
    LegacyPoseShaping(c.invertPosX, shipped.invertPosX, "Position", "InvertX", shaping, dropped);
    LegacyPoseShaping(c.invertPosY, shipped.invertPosY, "Position", "InvertY", shaping, dropped);
    LegacyPoseShaping(c.invertPosZ, shipped.invertPosZ, "Position", "InvertZ", shaping, dropped);

    out.toggle_key_name = KeyList(c.toggleKey, 'Y', "ToggleKey", dropped);
    out.cycle_tracking_mode_key_name = KeyList(c.trackingModeKey, 'G', "TrackingModeKey", dropped);

    // A row still at what the dev build ran on with no file is no player's choice, so it follows
    // Defaults.ini. The chords were fixed in code, so each hotkey's code decides alone. Each value
    // is compared as read, so a limit that is not finite follows Defaults.ini (N2) and one N4
    // clamped is the player's.
    LegacyFollowsDefaultsIni follows;
    follows.Setting(Concept::UdpPort, c.udpPort, shipped.udpPort);
    follows.Setting(Concept::EnableOnStartup, c.autoEnable, shipped.autoEnable);
    follows.TrackingMode(c.positionEnabled, shipped.positionEnabled);
    follows.Setting(Concept::LocalSmoothing, c.localSmoothing, shipped.localSmoothing);
    follows.Setting(Concept::RemoteSmoothing, c.remoteSmoothing, shipped.remoteSmoothing);
    follows.Setting(Concept::PositionLimitX, c.limitX, shipped.limitX);
    follows.Setting(Concept::PositionLimitY, c.limitY, shipped.limitY);
    follows.Setting(Concept::PositionLimitYDown, c.limitY, shipped.limitY);
    follows.Setting(Concept::PositionLimitZ, c.limitZ, shipped.limitZ);
    follows.Setting(Concept::PositionLimitZBack, c.limitZBack, shipped.limitZBack);
    follows.Setting(Concept::ToggleKey, c.toggleKey, shipped.toggleKey);
    follows.Setting(Concept::CycleTrackingModeKey, c.trackingModeKey, shipped.trackingModeKey);

    return read == legacy::ReadStatus::Absent
               ? ImportResult::Absent(std::move(dropped), std::move(shaping), follows.Concepts())
               : ImportResult::Imported(std::move(dropped), std::move(shaping), follows.Concepts());
}

}  // namespace

cameraunlock::config::ConfigTable<Config> MakeConfigTable() {
    cameraunlock::config::ConfigTable<Config> table = cameraunlock::config::HeadTrackingConfigTable<Config>(
        {Concept::UdpPort, Concept::EnableOnStartup, Concept::RotationEnabled, Concept::LocalSmoothing,
         Concept::RemoteSmoothing, Concept::PositionEnabled, Concept::PositionLimitX, Concept::PositionLimitY,
         Concept::PositionLimitYDown, Concept::PositionLimitZ, Concept::PositionLimitZBack, Concept::ToggleKey,
         Concept::CycleTrackingModeKey});
    table.Select(Concept::RotationEnabled).Writable().Select(Concept::PositionEnabled).Writable();
    return table;
}

cameraunlock::config::LegacyImport<Config> MakeLegacyImport() {
    return {&Import, legacy::ReadKeys()};
}

cameraunlock::config::ConfigOwnerOptions<Config> MakeConfigOwnerOptions(const std::wstring& folder,
                                                                        cameraunlock::config::DefaultsFile defaults) {
    const auto wide = [](const char* name) { return std::wstring(name, name + std::char_traits<char>::length(name)); };
    cameraunlock::config::ConfigOwnerOptions<Config> options;
    options.path = folder + wide(kConfigFileName);
    options.legacy_path = folder + wide(kLegacyConfigFileName);
    options.table = MakeConfigTable();
    options.import = MakeLegacyImport();
    options.header.display_name = kConfigDisplayName;
    options.defaults = std::move(defaults);
    return options;
}

}  // namespace AmnesiaHT

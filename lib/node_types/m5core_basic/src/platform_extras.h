#ifndef _PLATFORM_EXTRAS_H_
#define _PLATFORM_EXTRAS_H_

#include "platform_includes.h" // M5Unified, StickCP2 -> M5
#include "toolbox.h"

/**
 * @brief M5Stack Core (Basic/Gray/Fire) specific early initialization
 *
 * Called at the very beginning of setup() (see main.cpp), same as for the
 * M5StickC Plus2 / M5StickS3 (this node type reuses their drivers).
 * M5.begin() detects the board (board_M5Stack) and initializes display,
 * buttons, speaker, power chip IP5306 and - on the Fire - the IMU
 * (MPU6886 + BMM150) and the analog microphone (GPIO 34, M5.Mic does not
 * work there yet, see m5core_fire/src/pins.h).
 * It also pulls GPIO 15 low (M5GO bottom / Fire led bar), because a floating
 * GPIO 15 reduces the WiFi sensitivity.
 * No power hold pin is needed, the IP5306 keeps the power on.
 */
inline void iotempower_platform_early_init() {
    auto cfg = M5.config();
    M5.begin(cfg);
}

#endif // _PLATFORM_EXTRAS_H_

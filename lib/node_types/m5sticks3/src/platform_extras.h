#ifndef _PLATFORM_EXTRAS_H_
#define _PLATFORM_EXTRAS_H_

#include "platform_includes.h" // M5Unified, StickCP2 -> M5
#include "toolbox.h"

/**
 * @brief M5StickS3 specific early initialization
 *
 * Called at the very beginning of setup() (see main.cpp), same as for the
 * M5StickC Plus2. M5.begin() detects the board and initializes display, IMU,
 * audio and the power management chip (M5PM1, i2c 0x6E on SDA=47/SCL=48).
 *
 * Power related things M5.begin() does on the StickS3 (verified in the
 * M5Unified/M5GFX sources, useful when debugging without M5Unified):
 *   - display rail on: PM1 gpio2 (L3B_EN) push-pull output high
 *     (M5GFX board_detect/m5/pmic_ops.hpp, sticks3_power_on)
 *   - speaker amplifier off: PM1 gpio3 output low
 *     (M5Unified M5Unified.inl, _begin, "PA Control Pin Init")
 *   - 5V output (EXT_5V) on: PM1 register 0x06 (PWR_CFG) bit 3 (BOOST_EN)
 *     -> powers IR led, Grove port and Hat EXT_5V
 *     (M5Unified power/M5PM1_Class.inl setExtOutput, cfg.output_power=true)
 * No power hold pin is needed (unlike the M5StickC Plus2).
 */
inline void iotempower_platform_early_init() {
    auto cfg = M5.config();
    M5.begin(cfg);
}

#endif // _PLATFORM_EXTRAS_H_

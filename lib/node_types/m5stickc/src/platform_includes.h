#ifndef _PLATFORM_INCLUDES_H_
#define _PLATFORM_INCLUDES_H_

#ifdef ENV_M5STICKC
    #include <M5StickC.h>
#elif ENV_M5STICKC_PLUS
    #include <M5StickCPlus.h>
#elif ENV_M5STICKC_PLUS2
    #include <M5StickCPlus2.h>
#elif ENV_M5STICKS3
    // M5StickS3 (node type m5sticks3, inherits the m5stickc_plus2 drivers).
    // There is no StickS3 specific library, M5Unified supports it directly.
    // The M5StickCPlus2 library is only a thin wrapper whose StickCP2.Display,
    // .Imu, .Mic, .Speaker, .Power refer to the same members of M5, so the
    // plus2 drivers can be reused by mapping StickCP2 to M5.
    #include <M5Unified.h>
    #define StickCP2 M5
#elif defined(ENV_M5CORE_BASIC) || defined(ENV_M5CORE_FIRE)
    // M5Stack Core Basic/Fire (node types m5core_basic, m5core_fire), same
    // approach as for the StickS3: M5Unified + the m5stickc_plus2 drivers.
    #include <M5Unified.h>
    #define StickCP2 M5
#endif

#endif // _PLATFORM_INCLUDES_H_
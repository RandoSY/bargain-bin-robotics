#pragma once
#define ROOT_FW_MAJOR 2
#define ROOT_FW_MINOR 7
#define ROOT_PROTOCOL_MAJOR 1
#define ROOT_PROTOCOL_MINOR 3
#define ATLAS_LED_ACTIVE_LOW 1
#if defined(ATLAS_ALVIK)
#define ATLAS_DEFAULT_NAME "ATLAS-Alvik"
// Optional servo A pen lift. Calibrate angles with linkage detached first.
#define ATLAS_NEAR_BUMP 0
#define ATLAS_PEN_ENABLE 0
#define ATLAS_PEN_UP 85
#define ATLAS_PEN_DOWN 115
#elif defined(ATLAS_CUTE)
#define ATLAS_DEFAULT_NAME "ATLAS-Cute"
// Provisional only. Replace with your measured tire diameter & contact spacing.
#define CUTE_DIAMETER_MM 52.0
#define CUTE_TRACK_MM 90.0
#elif defined(ATLAS_XRP)
#define ATLAS_DEFAULT_NAME "ATLAS-XRP"
#else
#define ATLAS_DEFAULT_NAME "ATLAS-RT0"
#define ATLAS_BENCH 1
#endif
#ifdef ATLAS_BENCH
#define ATLAS_LED_PIN 8
#define ATLAS_BUTTON_PIN 9
#else
#define ATLAS_LED_PIN -1
#define ATLAS_BUTTON_PIN -1
#endif

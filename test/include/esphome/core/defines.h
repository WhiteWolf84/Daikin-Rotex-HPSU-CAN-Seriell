#pragma once

// Minimal replacement for the generated defines.h, used by the GoogleTest build only.
// ESPHome's own esphome/core/defines.h is a developer file that enables every feature
// (JSON, all platforms, ...) and does not compile without those libraries.
// CMakeLists.txt also copies this file over ESPHome's in the downloaded sources, because some
// headers include it as "defines.h" and so find ESPHome's file before this include path.

#define USE_HOST
#define ESPHOME_LOG_LEVEL ESPHOME_LOG_LEVEL_NONE

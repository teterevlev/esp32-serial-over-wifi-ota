#pragma once

#include <Arduino.h>
#include <cstdint>

#if __has_include("build_stamp.hpp")
#include "build_stamp.hpp"
#else
inline constexpr const char *FW_GIT_STAMP = "unknown";
#endif

// Set at build time: -DDEVICE_ID=42  (see build.sh)
#ifndef DEVICE_ID
#define DEVICE_ID 1
#endif

#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)

#define DEVICE_ID_STR STR(DEVICE_ID)

inline constexpr const char *kHostname = "oleg-maket-" DEVICE_ID_STR;
inline constexpr const char *kApSsidPrefix = "oleg-maket-" DEVICE_ID_STR "-setup";
inline constexpr const char *kFwGit = FW_GIT_STAMP;

inline constexpr uint16_t kHttpPort = 80;
inline constexpr uint16_t kDnsPort = 53;
inline constexpr uint16_t kWsPort = 81;
inline constexpr const char *kBtDefaultName = "HC-06";
inline constexpr const char *kBtDefaultPin = "1234";
inline constexpr uint32_t kStaTimeoutMs = 20000;
inline constexpr uint32_t kWifiReconnectIntervalMs = 10000;
inline constexpr uint8_t kMaxNets = 8;

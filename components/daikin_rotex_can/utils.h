#pragma once

#include "esphome/components/daikin_rotex_can/types.h"
#include "esphome/core/log.h"
#include "esphome/core/entity_base.h"
#include "esphome/core/hal.h"
#include "esphome/core/version.h"
#include <functional>
#include <memory>
#include <map>
#include <cstdio>
#include <string>
#include <vector>
#include <cstdint>

namespace esphome {
namespace daikin_rotex_can {

class Utils {
    friend class LogFilterText;

    using TVoidFunc = std::function<void()>;
public:
    /// Name of an entity. EntityBase::get_name() is deprecated from ESPHome 2026.11, its replacement
    /// write_name_to() does not exist before that version.
    static std::string entity_name(EntityBase const& entity) {
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
        char buffer[ENTITY_NAME_BUF_SIZE];
        return std::string(buffer, entity.write_name_to(buffer, sizeof(buffer)));
#else
        return entity.get_name().str();
#endif
    }

    template<typename... Args>
    static std::string format(const std::string& format, Args... args) {
        // Fast path: format into a stack buffer. The vast majority of log
        // messages fit, so we avoid a heap allocation entirely. Only the rare
        // oversized message falls back to an exact-size heap buffer.
        char stack_buffer[256];
        const int needed = std::snprintf(stack_buffer, sizeof(stack_buffer), format.c_str(), args...);
        if (needed < 0) {
            return std::string();
        }
        if (static_cast<size_t>(needed) < sizeof(stack_buffer)) {
            return std::string(stack_buffer, static_cast<size_t>(needed));
        }
        std::string result(static_cast<size_t>(needed), '\0');
        std::snprintf(result.data(), static_cast<size_t>(needed) + 1, format.c_str(), args...);
        return result;
    }

    template<typename First, typename ... T>
    static bool is_in(First &&first, T && ... t) {
        return ((first == t) || ...);
    }

    static std::string to_hex(TMessage const& data);
    // A CAN frame carries up to 8 payload bytes; TMessage holds only 7. Lets the
    // ingestion point dump the complete frame before it is truncated.
    //
    // Deliberately NOT an overload of to_hex(): TMessage is a std::array, so
    // `to_hex({1, 2, 3})` would become ambiguous between array and vector.
    static std::string to_hex_frame(std::vector<uint8_t> const& data);
    static bool find(std::string const& haystack, std::string const& needle);
    static std::vector<std::string> split(std::string const& str);
    static std::string to_hex(uint32_t value);
    static TMessage str_to_bytes(const std::string& str);
    static TMessage str_to_bytes_array8(const std::string& str);
    static std::map<uint16_t, std::string> str_to_map(const std::string& input);
    static uint16_t hex_to_uint16(const std::string& hexStr);
    static void setBytes(TMessage& data, int value, uint8_t offset, uint8_t len);

    // True only if the firmware is built with a log level that can actually emit
    // these messages (DEBUG or finer). When it isn't (e.g. logger.level: WARN in
    // production), the compiler folds this to `false` and dead-code-eliminates
    // the whole log() body below, so no formatting is done at all.
    static constexpr bool logging_enabled() {
        return ESPHOME_LOG_LEVEL >= ESPHOME_LOG_LEVEL_DEBUG;
    }

    // Cheap opt-in probe for very hot log sites. log() below always formats the
    // message before log_impl() gets to filter it, so a site that fires on every
    // CAN frame must not call it unconditionally. Checking the filter first costs
    // one substring search and keeps the formatting off the hot path entirely.
    static bool filter_contains(std::string const& token);

    template<typename... Args>
    static void log(std::string const& tag, std::string const& str_format, Args... args) {
        if (!logging_enabled()) {
            return;
        }
        log_impl(tag, Utils::format(str_format, args...));
    }

    static bool equals(float a, float b, float epsilon);

    /// Milliseconds since `since` (an earlier esphome::millis() value). The unsigned subtraction stays
    /// correct across the millis() overflow after 49.7 days, `millis() > since + interval` does not.
    static uint32_t millis_since(uint32_t since) { return esphome::millis() - since; }

private:
    static void log_impl(std::string const& tag, std::string const& formatted);
    static std::string to_hex_impl(uint8_t const* data, size_t size);

    static std::string g_log_filter;
};

inline bool Utils::equals(float a, float b, float epsilon) {
    return std::abs(a - b) <= epsilon;
}

}
}
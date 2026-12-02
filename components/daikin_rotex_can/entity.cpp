#include "esphome/components/daikin_rotex_can/entity.h"
#include "esphome/components/daikin_rotex_can/sensors.h"
#include "esphome/components/canbus/canbus.h"
#include "esphome/core/log.h"
#include <cmath>

namespace esphome {
namespace daikin_rotex_can {

static const char* TAG = "TEntity";

TEntity::TEntity()
: m_config()
, m_pCanbus(nullptr)
, m_pAccessor(nullptr)
, m_expected_response()
, m_last_handle_timestamp(0u)
, m_last_get_timestamp(0u)
, m_last_value_change_timestamp(0u)
, m_post_handle_lambda()
, m_has_invalid_value(false)
, m_invalid_value(0u)
{
}

std::array<uint16_t, 7> TEntity::calculate_response(TMessage const& message) {
    const uint16_t DC = 0xFFFF;
    std::array<uint16_t, 7> response = {DC, DC, DC, DC, DC, DC, DC};
    if (message[2] == 0xFA) {   // https://github.com/crycode-de/ioBroker.canbus/blob/master/well-known-messages/configs/rotex-hpsu.md
        response[2] = message[2];
        response[3] = message[3];
        response[4] = message[4];
    } else {
        response[2] = message[2];
    }
    return response;
}

bool TEntity::isGetInProgress() const {
    return is_command_configured() && m_last_get_timestamp > m_last_handle_timestamp && ((esphome::millis() - m_last_get_timestamp) < 3*1000); // Consider 3 sek => package is lost
}

bool TEntity::isMatch(uint32_t can_id, TMessage const& responseData) const {
    const bool is_set = (responseData[0] & 0x0F) == 0x00;
    const bool is_response = (responseData[0] & 0x0F) == 0x02;

    const bool is_our_response = can_id == m_config.can_id;                             // Listen for responses caused by our sendGet
    const bool is_rocon_panel_response = can_id == 0x10A && (is_response || is_set);    // Listen for responses and sets caused by RoCon control panel (0x10A)

    const bool is_valid = is_our_response || is_rocon_panel_response;

    if (is_valid) {
        for (uint32_t index = 0; index < responseData.size(); ++index) {
            if (m_expected_response[index] != DC && responseData[index] != m_expected_response[index]) {
                return false;
            }
        }
        return responseData.size() == 7;
    }
    return false;
}

bool TEntity::handle(uint32_t can_id, TMessage const& responseData) {
    if (isMatch(can_id, responseData)) {

        TEntity::TVariant current, previous;
        bool valid = false;

        if (m_config.data_offset > 0 && (m_config.data_offset + m_config.data_size) <= 7) {
            if (m_config.data_size >= 1 && m_config.data_size <= 2) {
                const uint16_t value = m_config.handle_lambda_set ? m_config.handle_lambda(responseData) :
                    (
                        m_config.data_size == 2 ?
                        (((responseData[m_config.data_offset] << 8) + responseData[m_config.data_offset + 1])) :
                        (responseData[m_config.data_offset])
                    );
                if (m_has_invalid_value && value == m_invalid_value) {
                    // The Daikin reports a fixed sentinel (e.g. 0x8000) when a
                    // value is unavailable/faulty. Skip it so we keep the last
                    // good state instead of publishing the bogus reading.
                    valid = false;
                    // Say so. Without this the sentinel path emits nothing at
                    // all (the log block below sits inside `if (valid)`), which
                    // makes "the machine answered 'unavailable'" look exactly
                    // like "the machine never answered" -- the two have very
                    // different causes. Only the 7 bytes this layer sees are
                    // available here; for the untruncated frame use "rawframe".
                    if constexpr (Utils::logging_enabled()) {
                        Utils::log("invalid", "%s can_id<%s> sentinel<%s> data<%s>",
                            getName().c_str(),
                            Utils::to_hex(can_id).c_str(),
                            Utils::to_hex(static_cast<uint32_t>(value)).c_str(),
                            Utils::to_hex(responseData).c_str());
                    }
                } else {
                    valid = handleValue(value, current, previous);
                }
            } else {
                ESP_LOGE(TAG, "handle() => Invalid data size: %d", m_config.data_size);
            }
        } else {
            ESP_LOGE(TAG, "handle() => Invalid data_offset: %d", m_config.data_offset);
        }

        if (valid) {
            const bool changed = current != previous;
            if (changed) {
                m_last_value_change_timestamp = esphome::millis();
                if (m_post_handle_lambda) {
                    m_post_handle_lambda(this, current, previous);
                }
            }

            // The value-to-string conversion and to_hex() calls below allocate
            // (std::to_string, stringstream); guard them at the call site since
            // Utils::log()'s internal logging_enabled() gate only dead-code-
            // eliminates its own body, not these caller-evaluated arguments.
            if constexpr (Utils::logging_enabled()) {
                std::string value;
                if (std::holds_alternative<uint32_t>(current)) {
                    value = std::to_string(std::get<uint32_t>(current));
                } else if (std::holds_alternative<uint8_t>(current)) {
                    value = std::to_string(std::get<uint8_t>(current));
                } else if (std::holds_alternative<float>(current)) {
                    value = std::to_string(std::get<float>(current));
                } else if (std::holds_alternative<bool>(current)) {
                    value = std::get<bool>(current) ? "on" : "off";
                } else if (std::holds_alternative<std::string>(current)) {
                    value = std::get<std::string>(current);
                } else {
                    value = "Unsupported value type!";
                }

                Utils::log("handle ", "%s<%s> can_id<%s> data<%s> changed<%d>",
                    getName().c_str(), value.c_str(), Utils::to_hex(can_id).c_str(), Utils::to_hex(responseData).c_str(), changed);
            }
        }
        m_last_handle_timestamp = esphome::millis();
        return true;
    }
    return false;
}

bool TEntity::sendGet(esphome::canbus::Canbus* pCanBus) {
    if (pCanBus == nullptr) {
        ESP_LOGE(TAG, "sendGet() => pCanbus is null!");
        return false;
    }

    const uint32_t can_id = 0x680;
    const bool use_extended_id = false;

    // same 3 s as isGetInProgress(): after that the request counts as lost
    if (m_last_get_timestamp > m_last_handle_timestamp && Utils::millis_since(m_last_get_timestamp) >= 3 * 1000) {
        ESP_LOGW(TAG, "sendGet() => no response to the previous request: %s", m_config.id.c_str());
    }

    pCanBus->send_data(can_id, use_extended_id, { m_config.command.begin(), m_config.command.end() });

    if constexpr (Utils::logging_enabled()) {
        Utils::log("sendGet", "%s can_id<%s> command<%s>",
            getName().c_str(), Utils::to_hex(can_id).c_str(), Utils::to_hex(m_config.command).c_str());
    }

    m_last_get_timestamp = esphome::millis();
    return true;
}

bool TEntity::sendSet(esphome::canbus::Canbus* pCanBus, float value) {
    if (pCanBus == nullptr) {
        ESP_LOGE(TAG, "sendSet() => pCanbus is null!");
        return false;
    }

    const uint32_t can_id = 0x680;
    const bool use_extended_id = false;

    TMessage command = TMessage(m_config.command);
    command[0] = 0x30;
    command[1] = 0x00;
    // value is already scaled by the divider (e.g. 27.3 * 10 = 272.99998): round instead of truncating;
    // negative values of signed entities become their two's complement
    const uint16_t raw = static_cast<uint16_t>(static_cast<int32_t>(std::lround(value)));
    if (m_config.set_lambda_set) {
        m_config.set_lambda(command, raw);
    } else {
        Utils::setBytes(command, raw, m_config.data_offset, m_config.data_size);
    }

    pCanBus->send_data(can_id, use_extended_id, { command.begin(), command.end() });
    if constexpr (Utils::logging_enabled()) {
        Utils::log("sendSet", "name<%s> value<%f> can_id<%s> command<%s>",
            getName().c_str(), value, Utils::to_hex(can_id).c_str(), Utils::to_hex(command).c_str());
    }

    sendGet(pCanBus);

    return true;
}

void TEntity::update(uint32_t millis) {
}

}
}
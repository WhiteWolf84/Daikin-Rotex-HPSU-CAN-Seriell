#include "esphome/components/daikin_rotex_can/entity_manager.h"
#include "esphome/core/hal.h"

namespace esphome {
namespace daikin_rotex_can {

static const char* TAG = "daikin_rotex_can";

namespace {
// Casts a (possibly const) entity to the requested type, logging a uniform
// message when the entity is missing or of the wrong type.
template<typename T, typename E>
T* cast_entity(E* pEntity, std::string const& id, char const* type_name, bool log_missing) {
    if (T* pTyped = entity_cast<T>(pEntity)) {
        return pTyped;
    }
    if (log_missing) {
        if (pEntity != nullptr) {
            ESP_LOGE(TAG, "Entity is not a %s: %s", type_name, pEntity->getName().c_str());
        } else {
            ESP_LOGE(TAG, "Entity not found (%s): %s", type_name, id.c_str());
        }
    }
    return nullptr;
}
} // namespace

TEntityManager::TEntityManager()
: m_entities()
, m_pCanbus(nullptr)
, m_last_handle(0u)
, m_delay_between_requests(250)
, m_set_request_queue()
{
}

void TEntityManager::add(TEntity* pEntity) {
    m_entities.push_back(pEntity);
    m_entity_by_id[pEntity->get_id()] = pEntity;
    m_entities_by_can_id[pEntity->get_config().can_id].push_back(pEntity);
}

void TEntityManager::removeInvalidRequests() {
    m_entities.erase(
        std::remove_if(
            m_entities.begin(),
            m_entities.end(),
            [](TEntity* pEntity) { return !pEntity->isGetSupported(); }
        ),
        m_entities.end()
    );

    // Rebuild the lookup indexes so they stay consistent with m_entities.
    m_entity_by_id.clear();
    m_entities_by_can_id.clear();
    for (TEntity* pEntity : m_entities) {
        m_entity_by_id[pEntity->get_id()] = pEntity;
        m_entities_by_can_id[pEntity->get_config().can_id].push_back(pEntity);
    }
}

CanSensor* TEntityManager::get_sensor(std::string const& id, bool log_missing) {
    return cast_entity<CanSensor>(get(id), id, "sensor", log_missing);
}

CanSensor const* TEntityManager::get_sensor(std::string const& id, bool log_missing) const {
    return cast_entity<const CanSensor>(get(id), id, "sensor", log_missing);
}

CanTextSensor* TEntityManager::get_text_sensor(std::string const& id, bool log_missing) {
    return cast_entity<CanTextSensor>(get(id), id, "text sensor", log_missing);
}

CanTextSensor const* TEntityManager::get_text_sensor(std::string const& id, bool log_missing) const {
    return cast_entity<const CanTextSensor>(get(id), id, "text sensor", log_missing);
}

CanBinarySensor const* TEntityManager::get_binary_sensor(std::string const& id, bool log_missing) const {
    return cast_entity<const CanBinarySensor>(get(id), id, "binary sensor", log_missing);
}

CanNumber const* TEntityManager::get_number(std::string const& id, bool log_missing) const {
    return cast_entity<const CanNumber>(get(id), id, "number", log_missing);
}

CanSelect* TEntityManager::get_select(std::string const& id) {
    return cast_entity<CanSelect>(get(id), id, "select", true);
}

CanSelect const* TEntityManager::get_select(std::string const& id) const {
    return cast_entity<const CanSelect>(get(id), id, "select", true);
}

bool TEntityManager::sendNextPendingRequest() {
    if (m_set_request_queue.empty() == false && is_allowed_by_delay_between_requests()) {
        auto request = m_set_request_queue.front();
        m_set_request_queue.pop_front();
        ESP_LOGI(TAG, "sendNextPendingRequest: Process queued set request => name: %s, value: %f, raw: %d",
            request.name.c_str(), request.value, request.raw);
        return sendSet(request.name, request.value, request.raw);
    }

    TEntity* pEntity = getNextGetRequestToSend();
    if (pEntity != nullptr) {
        return pEntity->sendGet(m_pCanbus);
    }
    return false;
}

bool TEntityManager::sendSet(std::string const& request_name, float value) {
    return sendSet(request_name, value, false);
}

bool TEntityManager::sendSetRaw(std::string const& request_name, uint16_t raw) {
    return sendSet(request_name, static_cast<float>(raw), true);
}

bool TEntityManager::sendSet(std::string const& request_name, float value, bool raw) {
    if (!is_allowed_by_delay_between_requests()) {
        ESP_LOGI(TAG, "sendSet: Add to queue => name: %s, value: %f, raw: %d", request_name.c_str(), value, raw);
        m_set_request_queue.push_back(SetRequest{request_name, value, raw});
        return false;
    }

    const auto it = std::find_if(m_entities.begin(), m_entities.end(),
        [&request_name](auto pEntity) { return pEntity->getName() == request_name; }
    );
    bool result = false;
    if (it != m_entities.end()) {
        result = (*it)->sendSet(m_pCanbus, raw ? value : value * (*it)->get_config().divider);
        m_last_handle = esphome::millis();
    } else {
        ESP_LOGE(TAG, "sendSet: Unknown request: %s", request_name.c_str());
    }
    return result;
}

void TEntityManager::handle(uint32_t can_id, TMessage const& responseData) {
    bool bHandled = false;

    if (can_id == 0x10A) {
        // RoCon panel responses/sets can match any entity regardless of its
        // configured can_id (see TEntity::isMatch), so scan them all.
        for (auto pEntity : m_entities) {
            if (pEntity->handle(can_id, responseData)) {
                bHandled = true;
                break;
            }
        }
    } else {
        // Any other frame can only match entities configured for exactly this
        // can_id: scan just that bucket. Ids with no entities (e.g. the
        // 0x600/0x680/0x780 panel bursts) cost zero iterations.
        const auto it = m_entities_by_can_id.find(can_id);
        if (it != m_entities_by_can_id.end()) {
            for (auto pEntity : it->second) {
                if (pEntity->handle(can_id, responseData)) {
                    bHandled = true;
                    break;
                }
            }
        }
    }

    m_last_handle = esphome::millis();
    if (!bHandled && Utils::logging_enabled()) {
        Utils::log("unhandled", "can_id<%s> data<%s>", Utils::to_hex(can_id).c_str(), Utils::to_hex(responseData).c_str());
    }
}

TEntity* TEntityManager::get(std::string const& id) {
    const auto it = m_entity_by_id.find(id);
    return it != m_entity_by_id.end() ? it->second : nullptr;
}

TEntity const* TEntityManager::get(std::string const& id) const {
    const auto it = m_entity_by_id.find(id);
    return it != m_entity_by_id.end() ? it->second : nullptr;
}

TEntity* TEntityManager::getNextGetRequestToSend() {
    const uint32_t now = esphome::millis();

    if (!is_allowed_by_delay_between_requests()) {
        return nullptr;
    }

    for (auto pEntity : m_entities) {
        if (pEntity->isGetInProgress()) {
            return nullptr;
        }
    }

    TEntity* pNext = nullptr;
    for (auto pEntity : m_entities) {
        if (pEntity->isGetNeeded()) {
            if (pNext == nullptr || pEntity->getOverdueTime() > pNext->getOverdueTime()) {
                pNext = pEntity;
            }
        }
    }
    return pNext;
}


}
}
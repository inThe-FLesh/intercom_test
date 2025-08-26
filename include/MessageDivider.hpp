#pragma once

#include <spdlog/logger.h>

#include <memory>
#include <nlohmann/json.hpp>
#include <queue>

#include "MqttPublisher.hpp"

namespace messages {
class MessageDivider {
   public:
    MessageDivider(std::shared_ptr<intercom::MqttPublisher> publisher,
                   std::shared_ptr<spdlog::logger> logger)
        : publisher_(publisher), logger_(logger) {}

    bool publish_long_msg(const nlohmann::json&);

   private:
    std::queue<std::string> divide_msg(const std::string);

    std::shared_ptr<intercom::MqttPublisher> publisher_;
    std::shared_ptr<spdlog::logger> logger_;
};
}  // namespace messages
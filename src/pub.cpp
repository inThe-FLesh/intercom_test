#include "pub.hpp"

#include <spdlog/common.h>
#include <spdlog/spdlog.h>
#include "MessageData.hpp"

int main() {
    auto logger = spdlog::stdout_color_mt("intercom_test");
    logger->set_level(spdlog::level::debug);
    logger->set_pattern("%^[%-8n] [%H:%M:%S.%e] [%l]%$ %v");

    auto pub = std::make_shared<intercom::MqttPublisher>("127.0.0.1", 1883);
    pub->connect();

    std::queue<nlohmann::json> message_queue;

    // message_queue.push(messages::get_mavlink_vehicle_t_msg());
    message_queue.push(messages::build_identification_msg());

    int rc1, rc2;

    messages::MessageDivider divider(pub, logger);

    while (!message_queue.empty()) {
        nlohmann::json j = message_queue.front();
        message_queue.pop();

        if (j.dump().size() > 255) {
            divider.publish_long_msg(j);
            continue;
        }

        logger->debug("Message length: " + std::to_string(j["data"].size()));
    }

    pub->disconnect();
    return (rc1 == 0 && rc2 == 0) ? 0 : 1;
}

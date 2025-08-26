#include "MessageDivider.hpp"

#include <spdlog/spdlog.h>

#include <chrono>
#include <queue>
#include <string_view>

#include "MqttPublisher.hpp"

static constexpr size_t kMsgCharLimit = 255;

namespace messages {

bool MessageDivider::publish_long_msg(const nlohmann::json& msg) {
    auto msg_blocks = divide_msg(msg.dump());  // assume overload exists for json

    auto block_cpy = msg_blocks;

    std::string uuid = "DJK4948SJKSL39";

    nlohmann::json header;
    header["id"] = uuid;
    header["msgs_to_follow"] = msg_blocks.size();
    header["type"] = "header";

    publisher_->publish_sync("test/topic", header.dump(), /*qos=*/0, false, std::chrono::seconds(10));

    while (!msg_blocks.empty()) {
    if (publisher_->publish_sync("test/topic", msg_blocks.front(), /*qos=*/0,
                                 /*retain=*/false) != 0)
        return false;
    msg_blocks.pop();  // <-- advance
}

return true;
}

std::queue<std::string> MessageDivider::divide_msg(const std::string msg) {
    std::queue<std::string> message_blocks;

    auto cursor = msg.begin();
    size_t full_blocks = msg.size() / kMsgCharLimit;

    while (full_blocks > 0) {
        message_blocks.emplace(cursor, cursor + kMsgCharLimit);
        cursor += kMsgCharLimit;
        --full_blocks;
    }

    // Push remainder only if any (avoid empty trailing chunk)
    if (cursor != msg.end()) {
        message_blocks.emplace(cursor, msg.end());
    }

    return message_blocks;
}

}  // namespace messages
// sub.cpp
#include "sub.hpp"

#include <spdlog/spdlog.h>

#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "MessageCombiner.hpp"

inline std::string payload_to_string(const mosquitto_message* msg) {
    return std::string(static_cast<const char*>(msg->payload),
                       static_cast<std::size_t>(msg->payloadlen));
}

static void on_connect(struct mosquitto* m, void*, int rc) {
    if (rc == 0) {
        mosquitto_subscribe(m, nullptr, "test/topic", 1);
        std::puts("SUB: connected & subscribed");
    } else {
        std::printf("SUB: connect failed rc=%d\n", rc);
    }
}

struct MessageHeader {
    std::string id;
    int msgs_to_follow;
};

static std::vector<MessageHeader> headers;
static bool assembling = false;  // were we assembling a multi-part message?
static messages::MessageCombiner combiner;

static void on_message(struct mosquitto*, void*, const struct mosquitto_message* msg) {
    std::string payload_str = std::string((char*)msg->payload);

    spdlog::info("Assembling: {} Headers: {}", assembling ? "true" : "false",
                 headers.size());

    for (auto& header : headers) {
        if (assembling && header.msgs_to_follow >= 0) {
            combiner.add_msg(header.id, payload_str);
            header.msgs_to_follow--;

            if (header.msgs_to_follow == 0) {
                spdlog::info("Combined message: {}", combiner.get_combined(header.id));
                header = {"", 0};
                assembling = false;
            }
        }
        return;
    }

    if (nlohmann::json::accept(payload_str)) {
        nlohmann::json json_header = nlohmann::json::parse(payload_str);
        assembling = true;
        headers.push_back({json_header.value("id", ""), json_header.value("msgs_to_follow", 0)});
        spdlog::info("Header: {}", payload_str);

        return;
    }
}

int main() {
    mosquitto_lib_init();
    struct mosquitto* m = mosquitto_new("sub-client", true, nullptr);

    int one = 1;
    mosquitto_int_option(m, MOSQ_OPT_TCP_NODELAY, one);  // lower latency

    mosquitto_connect_callback_set(m, on_connect);
    mosquitto_message_callback_set(m, on_message);

    if (mosquitto_connect(m, "127.0.0.1", 1883, 20) != MOSQ_ERR_SUCCESS) {
        std::puts("SUB: connect error");
        return 1;
    }
    mosquitto_loop_start(m);  // non-blocking I/O thread
    std::puts("SUB: running. Press Enter to quit.");
    std::getchar();

    mosquitto_loop_stop(m, true);
    mosquitto_destroy(m);
    mosquitto_lib_cleanup();
    return 0;
}

#pragma once
#include <chrono>
#include <future>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

struct mosquitto;

namespace intercom {

class MqttPublisher {
   public:
    MqttPublisher(std::string host = "127.0.0.1", int port = 1883,
                  std::string client_id_prefix = "intercom-pub");
    ~MqttPublisher();

    // Connect (starts internal IO thread). Throws std::runtime_error on failure.
    void connect(int keepalive_sec = 20);

    // Disconnect/stop IO thread (safe to call multiple times).
    void disconnect();

    // Fire-and-forget. Returns mosquitto rc (0 on success).
    int publish_ff(const std::string& topic, const nlohmann::json& j, int qos = 1,
                   bool retain = false);

    int publish_ff(const std::string& topic, const std::string j, int qos = 1,
                   bool retain = false);

    // Synchronous publish: waits for PUBACK/PUBCOMP when qos>0.
    // Returns 0 on success, MOSQ_ERR_* on error, or ETIMEDOUT on timeout.
    int publish_sync(const std::string& topic, const std::string& j, int qos = 1,
                     bool retain = false,
                     std::chrono::milliseconds timeout = std::chrono::seconds(2));

   private:
    std::string host_;
    int port_;
    std::string client_id_;
    mosquitto* m_ = nullptr;
    bool loop_started_ = false;

    // inflight mid -> completion
    struct Slot {
        std::promise<void> p;
    };
    std::mutex mu_;
    std::unordered_map<int, Slot> inflight_;

    static void on_connect(mosquitto*, void* obj, int rc);
    static void on_disconnect(mosquitto*, void* obj, int rc);
    static void on_publish(mosquitto*, void* obj, int mid);

    void start_loop_();
    void stop_loop_();
};

}  // namespace intercom

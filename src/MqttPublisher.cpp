#include "MqttPublisher.hpp"

#include <mosquitto.h>
#include <spdlog/spdlog.h>
#include <unistd.h>

#include <cstdio>
#include <future>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <unordered_map>

using namespace std::chrono_literals;

namespace intercom {

static void mosq_check(int rc, const char* what) {
    if (rc != MOSQ_ERR_SUCCESS) {
        throw std::runtime_error(std::string(what) + ": " + mosquitto_strerror(rc));
    }
}

MqttPublisher::MqttPublisher(std::string host, int port, std::string prefix)
    : host_(std::move(host)), port_(port) {
    mosquitto_lib_init();

    // unique client id
    char cid[128];
    std::snprintf(cid, sizeof(cid), "%s-%ld", prefix.c_str(), (long)getpid());
    client_id_ = cid;

    m_ = mosquitto_new(client_id_.c_str(), true, this);
    if (!m_) throw std::runtime_error("mosquitto_new failed");

    int one = 1;
    mosquitto_int_option(m_, MOSQ_OPT_TCP_NODELAY, one);
    mosquitto_connect_callback_set(m_, &MqttPublisher::on_connect);
    mosquitto_disconnect_callback_set(m_, &MqttPublisher::on_disconnect);
    mosquitto_publish_callback_set(m_, &MqttPublisher::on_publish);
}

MqttPublisher::~MqttPublisher() {
    disconnect();
    if (m_) {
        mosquitto_destroy(m_);
        m_ = nullptr;
    }
    mosquitto_lib_cleanup();
}

void MqttPublisher::connect(int keepalive_sec) {
    int rc = mosquitto_connect(m_, host_.c_str(), port_, keepalive_sec);
    mosq_check(rc, "mosquitto_connect");
    start_loop_();
}

void MqttPublisher::disconnect() {
    if (!m_) return;
    if (loop_started_) {
        mosquitto_disconnect(m_);
        stop_loop_();
    }
}

int MqttPublisher::publish_ff(const std::string& topic, const nlohmann::json& j, int qos,
                              bool retain) {
    const std::string payload = j.dump();

    if (payload.size() > 255) {
        spdlog::error("Message too long size: " + std::to_string(payload.size()) +
                      " Payload: " + payload);
    } else {
        std::cout << "Payload size: " << payload.size() << std::endl;
    }

    int rc =
        mosquitto_publish(m_, nullptr, topic.c_str(), static_cast<int>(payload.size()),
                          payload.data(), qos, retain);
    return rc;
}

int MqttPublisher::publish_ff(const std::string& topic, const std::string j, int qos,
                              bool retain) {
    const std::string payload = j.data();

    if (payload.size() > 255) {
        spdlog::error("Message too long size: " + std::to_string(payload.size()) +
                      " Payload: " + payload);
    } else {
        std::cout << "Payload size: " << payload.size() << std::endl;
    }

    int rc =
        mosquitto_publish(m_, nullptr, topic.c_str(), static_cast<int>(payload.size()),
                          payload.data(), qos, retain);
    return rc;
}

int MqttPublisher::publish_sync(const std::string& topic, const std::string& j,
                                int qos, bool retain, std::chrono::milliseconds timeout) {
    const std::string payload = j;

    if (payload.size() > 255) {
        spdlog::error("Message too long size: " + std::to_string(payload.size()) +
                      " Payload: " + payload);
    } else {
        std::cout << "Payload size: " << payload.size() << std::endl;
    }

    int mid = 0;
    {
        std::lock_guard<std::mutex> lk(mu_);
        // Reserve a slot before publish if qos>0
        if (qos > 0) {
            inflight_.emplace(0, Slot{});  // placeholder to avoid
                                           // rehash during publish
        }
    }

    int rc =
        mosquitto_publish(m_, (qos > 0) ? &mid : nullptr, topic.c_str(),
                          static_cast<int>(payload.size()), payload.data(), qos, retain);

    if (rc != MOSQ_ERR_SUCCESS) {
        // cleanup placeholder
        if (qos > 0) {
            std::lock_guard<std::mutex> lk(mu_);
            inflight_.erase(0);
        }
        return rc;
    }

    if (qos == 0) return 0;

    // replace placeholder key (0) with real mid
    std::future<void> fut;
    {
        std::lock_guard<std::mutex> lk(mu_);
        auto node = inflight_.extract(0);
        if (!node) {
            // should not happen; but avoid UB
            return MOSQ_ERR_INVAL;
        }
        node.key() = mid;
        auto it = inflight_.insert(std::move(node)).position;
        fut = it->second.p.get_future();
    }

    if (fut.wait_for(timeout) == std::future_status::timeout) {
        // let it finish eventually; report
        // timeout
        return ETIMEDOUT;
    }
    return 0;
}

void MqttPublisher::on_connect(mosquitto*, void* obj, int rc) {
    std::fprintf(stderr, "PUB: on_connect rc=%d (%s)\n", rc, mosquitto_strerror(rc));
}

void MqttPublisher::on_disconnect(mosquitto*, void* obj, int rc) {
    std::fprintf(stderr, "PUB: on_disconnect rc=%d\n", rc);
}

void MqttPublisher::on_publish(mosquitto*, void* obj, int mid) {
    auto* self = static_cast<MqttPublisher*>(obj);
    std::lock_guard<std::mutex> lk(self->mu_);
    auto it = self->inflight_.find(mid);
    if (it != self->inflight_.end()) {
        it->second.p.set_value();
        self->inflight_.erase(it);
    }
}

void MqttPublisher::start_loop_() {
    if (!loop_started_) {
        mosquitto_loop_start(m_);
        loop_started_ = true;
    }
}

void MqttPublisher::stop_loop_() {
    if (loop_started_) {
        mosquitto_loop_stop(m_, true);
        loop_started_ = false;
    }
}

}  // namespace intercom

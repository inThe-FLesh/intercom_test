#pragma once
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_DEBUG
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>

#include <cstdio>
#include <nlohmann/json.hpp>
#include <queue>
#include <string_view>

#include "MqttPublisher.hpp"
#include "MessageData.hpp"
#include <stdexcept>
#include <iostream>
#include "MessageDivider.hpp"

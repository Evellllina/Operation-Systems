#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

using Clock = std::chrono::steady_clock;

struct Message {
    unsigned long long request;
    Clock::time_point deadline;
    std::vector<int> route;
    std::size_t position;
    bool reply;
    std::string body;
};

std::string encode_message(const Message& message);
std::optional<Message> decode_message(const std::string& data);

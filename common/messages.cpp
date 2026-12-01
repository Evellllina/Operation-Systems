#include "messages.hpp"

#include <sstream>

std::string encode_message(const Message& message)
{
    std::ostringstream stream;
    stream << message.request << ' ' << message.deadline.time_since_epoch().count()
           << ' ' << message.position << ' ' << message.reply << ' ' << message.route.size();
    for (const int hop : message.route) {
        stream << ' ' << hop;
    }
    stream << ' ' << message.body;
    return stream.str();
}

std::optional<Message> decode_message(const std::string& data)
{
    std::istringstream input(data);
    Message message{};
    Clock::duration::rep ticks;
    std::size_t count;
    if (!(input >> message.request >> ticks >> message.position >> message.reply >> count) ||
        count > data.size() || message.position >= count) {
        return std::nullopt;
    }
    message.deadline = Clock::time_point(Clock::duration(ticks));
    for (std::size_t i = 0; i < count; ++i) {
        int hop;
        if (!(input >> hop)) {
            return std::nullopt;
        }
        message.route.push_back(hop);
    }
    input.get();
    std::getline(input, message.body);
    return message;
}

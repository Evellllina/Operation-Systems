#include "mailbox.hpp"

#include <stdexcept>
#include <utility>
#include <zmq.h>

Mailbox::Mailbox(std::string directory, int address)
    : directory_(std::move(directory)), context_(zmq_ctx_new())
{
    if (!context_) {
        throw std::runtime_error(zmq_strerror(zmq_errno()));
    }
    inbox_ = zmq_socket(context_, ZMQ_PULL);
    if (!inbox_ || zmq_bind(inbox_, endpoint(address).c_str()) < 0) {
        const std::string error = zmq_strerror(zmq_errno());
        if (inbox_) {
            zmq_close(inbox_);
        }
        zmq_ctx_term(context_);
        throw std::runtime_error(error);
    }
}

Mailbox::~Mailbox()
{
    for (const auto& entry : outboxes_) {
        zmq_close(entry.second);
    }
    zmq_close(inbox_);
    zmq_ctx_term(context_);
}

std::string Mailbox::endpoint(int address) const
{
    return "ipc://" + directory_ + "/" + std::to_string(address);
}

void Mailbox::forget(int address)
{
    const auto it = outboxes_.find(address);
    if (it != outboxes_.end()) {
        zmq_close(it->second);
        outboxes_.erase(it);
    }
}

bool Mailbox::send(const Message& message)
{
    const int address = message.route.at(message.position);
    auto it = outboxes_.find(address);
    if (it == outboxes_.end()) {
        void* socket = zmq_socket(context_, ZMQ_PUSH);
        if (!socket) {
            return false;
        }
        const int linger = 0;
        zmq_setsockopt(socket, ZMQ_LINGER, &linger, sizeof linger);
        if (zmq_connect(socket, endpoint(address).c_str()) < 0) {
            zmq_close(socket);
            return false;
        }
        it = outboxes_.emplace(address, socket).first;
    }

    const std::string data = encode_message(message);
    return zmq_send(it->second, data.data(), data.size(), ZMQ_DONTWAIT) >= 0;
}

std::optional<Message> Mailbox::receive()
{
    zmq_msg_t frame;
    zmq_msg_init(&frame);
    if (zmq_msg_recv(&frame, inbox_, ZMQ_DONTWAIT) < 0) {
        zmq_msg_close(&frame);
        return std::nullopt;
    }
    const std::string data(static_cast<const char*>(zmq_msg_data(&frame)), zmq_msg_size(&frame));
    zmq_msg_close(&frame);

    return decode_message(data);
}

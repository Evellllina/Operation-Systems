#pragma once

#include "messages.hpp"

#include <map>

class Mailbox {
public:
    Mailbox(std::string directory, int address);
    ~Mailbox();
    Mailbox(const Mailbox&) = delete;
    Mailbox& operator=(const Mailbox&) = delete;

    void* socket() const { return inbox_; }
    bool send(const Message& message);
    std::optional<Message> receive();
    void forget(int address);

private:
    std::string endpoint(int address) const;
    std::string directory_;
    void* context_;
    void* inbox_ = nullptr;
    std::map<int, void*> outboxes_;
};

#include "mailbox.hpp"

#include <cerrno>
#include <csignal>
#include <iostream>
#include <sstream>
#include <sys/prctl.h>
#include <unistd.h>
#include <zmq.h>

std::string execute(const std::string& command, int id, std::map<std::string, int>& values)
{
    if (command == "ping") {
        return "Ok: 1";
    }
    std::istringstream input(command);
    std::string action, key;
    input >> action >> key;
    const std::string ok = "Ok:" + std::to_string(id);
    if (action == "set") {
        int value;
        if (!(input >> value)) {
            return "Error:" + std::to_string(id) + ": Invalid arguments";
        }
        values[key] = value;
        return ok;
    }
    const auto it = values.find(key);
    return ok + ": " + (it == values.end() ? "'" + key + "' not found" :
                        std::to_string(it->second));
}

int main(int argc, char** argv)
{
    try {
        if (argc != 5 || prctl(PR_SET_PDEATHSIG, SIGKILL) < 0 ||
            getppid() != std::stoi(argv[4])) {
            return 1;
        }
        const int address = std::stoi(argv[2]);
        const int id = std::stoi(argv[3]);
        Mailbox mailbox(argv[1], address);
        std::map<std::string, int> values;
        zmq_pollitem_t incoming{mailbox.socket(), 0, ZMQ_POLLIN, 0};
        for (;;) {
            if (zmq_poll(&incoming, 1, -1) < 0) {
                if (zmq_errno() == EINTR) {
                    continue;
                }
                return 1;
            }
            auto message = mailbox.receive();
            if (!message || Clock::now() >= message->deadline || message->position == 0 ||
                message->route[message->position] != address) {
                continue;
            }
            if (!message->reply && message->position + 1 == message->route.size()) {
                message->body = execute(message->body, id, values);
                message->reply = true;
            }
            if (message->reply) {
                --message->position;
            } else {
                ++message->position;
            }
            mailbox.send(*message);
        }
    } catch (const std::exception& error) {
        std::cerr << "Worker error: " << error.what() << '\n';
        return 1;
    }
}

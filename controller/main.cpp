#include "mailbox.hpp"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <spawn.h>
#include <sstream>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>
#include <zmq.h>

extern char** environ;

namespace {

constexpr int root = -1;
constexpr auto timeout = std::chrono::seconds(1);
volatile std::sig_atomic_t stopping = 0;

void stop(int)
{
    stopping = 1;
}

void print(const std::string& line)
{
    std::cout << line << std::endl;
}

bool at_end(std::istringstream& input)
{
    input >> std::ws;
    return input.eof();
}

bool valid_key(const std::string& key)
{
    return !key.empty() &&
           key.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789")
               == std::string::npos;
}

class Directory {
public:
    Directory()
    {
        char path[] = "/tmp/lab678-XXXXXX";
        const char* result = mkdtemp(path);
        if (!result) {
            throw std::runtime_error(std::strerror(errno));
        }
        name = result;
    }

    ~Directory()
    {
        std::error_code error;
        std::filesystem::remove_all(name, error);
    }

    std::string name;
};

struct Node {
    int parent;
    int address;
    pid_t pid;
};

struct Pending {
    int id;
    Clock::time_point deadline;
};

class Controller {
public:
    void run()
    {
        std::string input;
        bool reading = true;
        while (!stopping && (reading || !pending_.empty())) {
            reap();
            zmq_pollitem_t items[] = {
                {mailbox_.socket(), 0, ZMQ_POLLIN, 0},
                {nullptr, STDIN_FILENO, ZMQ_POLLIN, 0}
            };
            const int polled = zmq_poll(items, reading ? 2 : 1, 50);
            if (polled < 0 && zmq_errno() != EINTR) {
                throw std::runtime_error(zmq_strerror(zmq_errno()));
            }
            if (items[0].revents & ZMQ_POLLIN) {
                receive_replies();
            }
            expire();
            if (reading && (items[1].revents & (ZMQ_POLLIN | ZMQ_POLLERR))) {
                char buffer[4096];
                const auto count = read(STDIN_FILENO, buffer, sizeof buffer);
                if (count < 0 && errno == EINTR) {
                    continue;
                }
                if (count < 0) {
                    throw std::runtime_error(std::strerror(errno));
                }
                if (count == 0) {
                    reading = false;
                    if (!input.empty()) {
                        command(input);
                    }
                    continue;
                }
                input.append(buffer, static_cast<std::size_t>(count));
                std::size_t begin = 0;
                for (auto end = input.find('\n'); end != std::string::npos && !stopping;
                     end = input.find('\n', begin)) {
                    command(input.substr(begin, end - begin));
                    begin = end + 1;
                    receive_replies();
                    expire();
                }
                input.erase(0, begin);
            }
        }
    }

    ~Controller()
    {
        for (auto& entry : nodes_) {
            if (entry.second.pid > 0) {
                kill(entry.second.pid, SIGKILL);
            }
        }
        for (auto& entry : nodes_) {
            stop_process(entry.second);
        }
    }

private:
    void command(const std::string& line)
    {
        std::istringstream input(line);
        std::string action;
        int id;
        if (!(input >> action)) {
            return;
        }
        if (!(input >> id)) {
            print("Error: Invalid command");
            return;
        }
        reap();
        if (action == "create") {
            int parent = root;
            if (!at_end(input) && (!(input >> parent) || !at_end(input))) {
                print("Error: Invalid command");
                return;
            }
            create(id, parent);
        } else if (action == "exec") {
            execute(id, input);
        } else if (action == "ping" && at_end(input)) {
            print(nodes_.count(id) == 0 ? "Error: Not found" :
                  (probe(id) ? "Ok: 1" : "Ok: 0"));
        } else if (action == "remove" && at_end(input)) {
            remove(id);
        } else {
            print("Error: Invalid command");
        }
    }

    std::vector<int> route_to(int id) const
    {
        std::vector<int> route;
        while (id != root) {
            const auto node = nodes_.find(id);
            if (node == nodes_.end() || node->second.pid == 0) {
                return {};
            }
            route.push_back(node->second.address);
            id = node->second.parent;
        }
        route.push_back(0);
        std::reverse(route.begin(), route.end());
        return route;
    }

    bool probe(int id, bool starting = false)
    {
        auto route = route_to(id);
        if (route.size() < 2) {
            return false;
        }
        const Message request{++sequence_, Clock::now() + (starting ? timeout * 3 : timeout),
                              std::move(route), 1, false, "ping"};
        if (!mailbox_.send(request)) {
            return false;
        }
        while (!stopping && Clock::now() < request.deadline) {
            if (receive_replies(request.request)) {
                return true;
            }
            expire();
            reap();
            if (route_to(id).empty()) {
                break;
            }
            wait_for_reply();
        }
        return false;
    }

    void create(int id, int parent)
    {
        if (id == root) {
            print("Error: Reserved id");
            return;
        }
        if (nodes_.count(id)) {
            print("Error: Already exists");
            return;
        }
        if (parent != root) {
            if (!nodes_.count(parent)) {
                print("Error: Parent not found");
                return;
            }
            if (!probe(parent)) {
                print("Error: Parent is unavailable");
                return;
            }
        }
        const int address = ++last_address_;
        std::string binary = worker_.string();
        std::string address_arg = std::to_string(address);
        std::string id_arg = std::to_string(id);
        std::string controller_arg = std::to_string(getpid());
        char* args[] = {binary.data(), directory_.name.data(), address_arg.data(),
                        id_arg.data(), controller_arg.data(), nullptr};
        pid_t pid;
        const int result = posix_spawn(&pid, binary.c_str(), nullptr, nullptr, args, environ);
        if (result != 0) {
            print("Error: " + std::string(std::strerror(result)));
            return;
        }
        auto it = nodes_.emplace(id, Node{parent, address, pid}).first;
        if (!probe(id, true)) {
            stop_process(it->second);
            mailbox_.forget(address);
            nodes_.erase(it);
            print("Error: Node failed to start");
            return;
        }
        print("Ok: " + std::to_string(pid));
    }

    void execute(int id, std::istringstream& input)
    {
        const std::string error = "Error:" + std::to_string(id) + ": ";
        std::string key;
        if (!(input >> key) || !valid_key(key)) {
            print(error + "Invalid arguments");
            return;
        }
        std::string body = "get " + key;
        if (!at_end(input)) {
            int value;
            if (!(input >> value) || !at_end(input)) {
                print(error + "Invalid arguments");
                return;
            }
            body = "set " + key + ' ' + std::to_string(value);
        }
        if (!nodes_.count(id)) {
            print(error + "Not found");
            return;
        }
        auto route = route_to(id);
        if (route.empty()) {
            print(error + "Node is unavailable");
            return;
        }
        const Message request{++sequence_, Clock::now() + timeout, std::move(route),
                              1, false, std::move(body)};
        if (mailbox_.send(request)) {
            pending_.emplace(request.request, Pending{id, request.deadline});
        } else {
            print(error + "Node is unavailable");
        }
    }

    void remove(int id)
    {
        const auto node = nodes_.find(id);
        if (node == nodes_.end()) {
            print("Error: Not found");
            return;
        }
        while (!stopping && !pending_.empty()) {
            receive_replies();
            expire();
            if (!pending_.empty()) {
                wait_for_reply();
            }
        }
        if (!probe(id)) {
            print("Error: Node is unavailable");
            return;
        }
        for (auto& entry : nodes_) {
            if (entry.second.parent == id) {
                entry.second.parent = node->second.parent;
            }
        }
        stop_process(node->second);
        mailbox_.forget(node->second.address);
        nodes_.erase(node);
        print("Ok");
    }

    bool receive_replies(unsigned long long probe_id = 0)
    {
        while (auto reply = mailbox_.receive()) {
            if (!reply->reply || reply->position != 0 || reply->route.front() != 0 ||
                Clock::now() >= reply->deadline) {
                continue;
            }
            if (probe_id && reply->request == probe_id && reply->body == "Ok: 1") {
                return true;
            }
            const auto item = pending_.find(reply->request);
            if (item != pending_.end()) {
                print(reply->body);
                pending_.erase(item);
            }
        }
        return false;
    }

    void expire()
    {
        const auto now = Clock::now();
        for (auto it = pending_.begin(); it != pending_.end();) {
            if (now >= it->second.deadline || route_to(it->second.id).empty()) {
                print("Error:" + std::to_string(it->second.id) + ": Node is unavailable");
                it = pending_.erase(it);
            } else {
                ++it;
            }
        }
    }

    void wait_for_reply()
    {
        zmq_pollitem_t incoming{mailbox_.socket(), 0, ZMQ_POLLIN, 0};
        if (zmq_poll(&incoming, 1, 25) < 0 && zmq_errno() != EINTR) {
            throw std::runtime_error(zmq_strerror(zmq_errno()));
        }
    }

    void reap()
    {
        for (auto& entry : nodes_) {
            auto& node = entry.second;
            if (node.pid > 0 && waitpid(node.pid, nullptr, WNOHANG) == node.pid) {
                node.pid = 0;
                mailbox_.forget(node.address);
            }
        }
    }

    static void stop_process(Node& node)
    {
        if (node.pid > 0) {
            kill(node.pid, SIGKILL);
            while (waitpid(node.pid, nullptr, 0) < 0 && errno == EINTR) {
            }
            node.pid = 0;
        }
    }

    Directory directory_;
    Mailbox mailbox_{directory_.name, 0};
    std::filesystem::path worker_ = std::filesystem::canonical("/proc/self/exe")
                                        .parent_path() / "worker";
    std::map<int, Node> nodes_;
    std::map<unsigned long long, Pending> pending_;
    unsigned long long sequence_ = 0;
    int last_address_ = 0;
};

}

int main()
{
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    try {
        Controller controller;
        controller.run();
    } catch (const std::exception& error) {
        print("Error: " + std::string(error.what()));
        return 1;
    }
}

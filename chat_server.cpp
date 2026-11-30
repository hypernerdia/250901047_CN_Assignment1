// chat_server.cpp - Multi-user chat server using select() (R1-R9, R11)
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include "net.hpp"

using namespace std;

constexpr size_t MAX_CLIENTS = 60;
constexpr size_t MAX_LINE = 1024;

struct Client {
    net::Socket sock;
    string name;
    string inbuf;
};

static bool valid_nick(const string& s) {
    if (s.size() < 1 || s.size() > 16) return false;
    for (unsigned char c : s) {
        if (!(isalnum(c) || c == '_')) return false;
    }
    return true;
}

static bool nick_in_use(const vector<Client>& clients, const string& name, size_t skip_idx) {
    for (size_t i = 0; i < clients.size(); ++i) {
        if (i != skip_idx && clients[i].name == name) return true;
    }
    return false;
}

static void broadcast_line(vector<Client>& clients, const string& line, size_t exclude_idx) {
    string wire = line + "\n";
    for (size_t i = 0; i < clients.size(); ++i) {
        if (i == exclude_idx) continue;
        net::send_all(clients[i].sock.get(), wire.data(), wire.size());
    }
}

static void send_line(socket_t s, const string& line) {
    string wire = line + "\n";
    net::send_all(s, wire.data(), wire.size());
}

static string make_default_nick(const vector<Client>& clients, int& next_id) {
    for (;;) {
        string candidate = "user" + to_string(next_id++);
        bool used = false;
        for (const auto& c : clients) {
            if (c.name == candidate) {
                used = true;
                break;
            }
        }
        if (!used) return candidate;
    }
}

// Returns false if this client should be disconnected (/quit or error).
static bool handle_line(vector<Client>& clients, size_t idx, string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    if (line.size() > MAX_LINE) {
        send_line(clients[idx].sock.get(), "Error: line too long");
        return true;
    }

    if (line == "/quit") {
        return false;
    }

    if (line == "/who") {
        string out = "Users:";
        for (const auto& c : clients) {
            out += " " + c.name;
        }
        send_line(clients[idx].sock.get(), out);
        return true;
    }

    if (line == "/nick" || line.rfind("/nick ", 0) == 0) {
        string arg = (line.size() > 6) ? line.substr(6) : "";
        while (!arg.empty() && arg.front() == ' ') arg.erase(arg.begin());
        if (!valid_nick(arg)) {
            send_line(clients[idx].sock.get(), "Error: invalid nickname");
            return true;
        }
        if (nick_in_use(clients, arg, idx)) {
            send_line(clients[idx].sock.get(), "Error: that name is in use");
            return true;
        }
        string old_name = clients[idx].name;
        clients[idx].name = arg;
        string notice = old_name + " is now " + arg;
        cout << notice << endl;
        broadcast_line(clients, notice, static_cast<size_t>(-1));
        return true;
    }

    if (!line.empty() && line[0] == '/') {
        send_line(clients[idx].sock.get(), "Error: unknown command");
        return true;
    }

    string msg = clients[idx].name + ": " + line;
    cout << msg << endl;
    broadcast_line(clients, msg, idx);
    return true;
}

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "6000";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Chat server on port " << port << endl;

        vector<Client> clients;
        int next_id = 1;

        for (;;) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(listener.get(), &rfds);
            socket_t maxfd = listener.get();

            for (const auto& c : clients) {
                FD_SET(c.sock.get(), &rfds);
                if (c.sock.get() > maxfd) maxfd = c.sock.get();
            }

            int ready = select(static_cast<int>(maxfd) + 1, &rfds, nullptr, nullptr, nullptr);
            if (ready < 0) {
                if (net::last_error() == EINTR) continue;
                net::fail("select");
            }

            if (FD_ISSET(listener.get(), &rfds)) {
                sockaddr_storage peer{};
                sock_len peer_len = sizeof peer;
                net::Socket s(accept(listener.get(),
                                     reinterpret_cast<sockaddr*>(&peer), &peer_len));
                if (s.valid()) {
                    if (clients.size() >= MAX_CLIENTS) {
                        send_line(s.get(), "Error: server full");
                    } else {
                        string nick = make_default_nick(clients, next_id);
                        string join_msg = nick + " joined";
                        cout << join_msg << endl;
                        broadcast_line(clients, join_msg, static_cast<size_t>(-1));
                        clients.push_back(Client{move(s), nick, ""});
                        send_line(clients.back().sock.get(), "Welcome " + nick);
                    }
                }
            }

            for (size_t i = 0; i < clients.size(); ) {
                socket_t fd = clients[i].sock.get();
                if (!FD_ISSET(fd, &rfds)) {
                    ++i;
                    continue;
                }

                char buf[1024];
                long long n = net::recv_some(fd, buf, sizeof buf);
                bool drop = (n <= 0);

                if (!drop) {
                    clients[i].inbuf.append(buf, static_cast<size_t>(n));
                    size_t pos = 0;
                    while ((pos = clients[i].inbuf.find('\n')) != string::npos) {
                        string line = clients[i].inbuf.substr(0, pos);
                        clients[i].inbuf.erase(0, pos + 1);
                        if (!handle_line(clients, i, move(line))) {
                            drop = true;
                            break;
                        }
                    }
                }

                if (drop) {
                    string left_name = clients[i].name;
                    clients.erase(clients.begin() + static_cast<ptrdiff_t>(i));
                    string left_msg = left_name + " left";
                    cout << left_msg << endl;
                    broadcast_line(clients, left_msg, static_cast<size_t>(-1));
                    continue;
                }

                ++i;
            }
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

// thread_server.cpp - One std::thread per connected client
#include <atomic>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include "net.hpp"

using namespace std;

static mutex g_io_mutex;
static atomic<int> g_active_clients{0};

static void handle_client(net::Socket client, string who) {
    int count = ++g_active_clients;
    {
        lock_guard<mutex> lock(g_io_mutex);
        cout << "Client " << who << " connected | Active clients: " << count << endl;
    }

    char buf[1024];
    for (;;) {
        long long n = net::recv_some(client.get(), buf, sizeof buf);
        if (n <= 0) break;
        if (!net::send_all(client.get(), buf, static_cast<size_t>(n))) break;
    }

    int remaining = --g_active_clients;
    {
        lock_guard<mutex> lock(g_io_mutex);
        cout << "Client " << who << " disconnected | Active clients: " << remaining << endl;
    }
}

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "5000";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Thread server on port " << port << endl;

        for (;;) {
            sockaddr_storage peer{};
            sock_len peer_len = sizeof peer;
            net::Socket client(accept(listener.get(),
                                      reinterpret_cast<sockaddr*>(&peer), &peer_len));
            if (!client.valid()) {
                lock_guard<mutex> lock(g_io_mutex);
                cerr << "accept failed: " << net::error_text(net::last_error()) << "\n";
                continue;
            }

            string who = net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len);
            thread(handle_client, move(client), move(who)).detach();
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

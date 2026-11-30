// chat_client.cpp - Two-thread chat client using net.hpp only (R10, R11)
#include <atomic>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include "net.hpp"

using namespace std;

static mutex g_out_mutex;

static void recv_loop(socket_t s, atomic<bool>& running) {
    string pending;
    char buf[1024];
    while (running.load()) {
        long long n = net::recv_some(s, buf, sizeof buf);
        if (n <= 0) {
            running.store(false);
            lock_guard<mutex> lock(g_out_mutex);
            cout << "\n[Disconnected from server]\n";
            cout.flush();
            break;
        }
        pending.append(buf, static_cast<size_t>(n));
        size_t pos = 0;
        while ((pos = pending.find('\n')) != string::npos) {
            string line = pending.substr(0, pos);
            pending.erase(0, pos + 1);
            lock_guard<mutex> lock(g_out_mutex);
            cout << line << "\n";
            cout.flush();
        }
    }
}

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    const char* port = (argc > 2) ? argv[2] : "6000";
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect(host, port);

        atomic<bool> running{true};
        thread reader(recv_loop, s.get(), ref(running));

        string line;
        while (running.load() && getline(cin, line)) {
            if (!running.load()) break;
            string out = line + "\n";
            if (!net::send_all(s.get(), out.data(), out.size())) {
                break;
            }
            if (line == "/quit") {
                break;
            }
        }

        running.store(false);
        net::shutdown_send(s.get());
        s.reset();
        if (reader.joinable()) {
            reader.join();
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

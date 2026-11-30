// echo_server.cpp - Tutorial 4
// Echo each line back to the client until EOF or client disconnects.
#include <iostream>
#include <string>
#include "net.hpp"

using namespace std;

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "7007";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Echo server on port " << port << endl;

        for (;;) {
            sockaddr_storage peer{};
            sock_len peer_len = sizeof peer;
            net::Socket client(accept(listener.get(),
                                      reinterpret_cast<sockaddr*>(&peer), &peer_len));
            if (!client.valid()) continue;

            string who = net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len);
            cout << "Client connected: " << who << endl;

            string pending;
            char buf[512];
            for (;;) {
                long long n = net::recv_some(client.get(), buf, sizeof buf);
                if (n <= 0) break;

                pending.append(buf, static_cast<size_t>(n));
                size_t pos = 0;
                while ((pos = pending.find('\n', pos)) != string::npos) {
                    string line = pending.substr(0, pos + 1);
                    pending.erase(0, pos + 1);
                    pos = 0;

                    if (!net::send_all(client.get(), line.data(), line.size())) {
                        pending.clear();
                        goto done_client;
                    }
                }
            }

        done_client:
            cout << "Client disconnected: " << who << endl;
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

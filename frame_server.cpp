// frame_server.cpp - Length-prefixed message framing server
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include "net.hpp"

using namespace std;

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "5001";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Frame server on port " << port << "\n";

        for (;;) {
            net::Socket client(accept(listener.get(), nullptr, nullptr));
            if (!client.valid()) continue;

            string msg;
            while (net::recv_msg(client.get(), msg)) {
                cout << "Got " << msg.size() << " bytes\n";
                transform(msg.begin(), msg.end(), msg.begin(),
                          [](unsigned char c) { return static_cast<char>(toupper(c)); });
                if (!net::send_msg(client.get(), msg)) break;
            }
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

// frame_client.cpp - Send each argument as a length-prefixed frame and read replies
#include <iostream>
#include <string>
#include "net.hpp"

using namespace std;

int main(int argc, char** argv) {
    if (argc < 4) {
        cerr << "Usage: frame_client HOST PORT MSG...\n";
        return 2;
    }
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect(argv[1], argv[2]);

        for (int i = 3; i < argc; ++i) {
            if (!net::send_msg(s.get(), argv[i])) {
                cerr << "send failed\n";
                return 1;
            }
        }
        for (int i = 3; i < argc; ++i) {
            string reply;
            if (!net::recv_msg(s.get(), reply)) {
                cerr << "recv failed\n";
                return 1;
            }
            cout << "Reply: " << reply << "\n";
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

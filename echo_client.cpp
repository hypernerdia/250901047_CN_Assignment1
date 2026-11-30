// echo_client.cpp - Tutorial 4
// Read lines from stdin, send each line to the echo server, and print the reply.
#include <iostream>
#include <string>
#include "net.hpp"

using namespace std;

int main(int argc, char** argv) {
    const char* host = (argc > 1) ? argv[1] : "127.0.0.1";
    const char* port = (argc > 2) ? argv[2] : "7007";
    try {
        net::Runtime runtime;
        net::Socket s = net::tcp_connect(host, port);

        string line;
        while (getline(cin, line)) {
            line.push_back('\n');
            if (!net::send_all(s.get(), line.data(), line.size())) {
                cerr << "Send failed\n";
                return 1;
            }

            string reply;
            char ch;
            for (;;) {
                long long n = net::recv_some(s.get(), &ch, 1);
                if (n <= 0) {
                    cerr << "Server closed connection\n";
                    return 1;
                }
                reply.push_back(ch);
                if (ch == '\n') break;
            }

            cout << reply;
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

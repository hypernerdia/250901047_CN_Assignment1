#include "net.hpp"
#include <iostream>
#include <string>

using namespace std;

int main() {
    string host = "127.0.0.1";
    string port = "8080";

    try {
        net::Runtime rt;
        net::Socket sock = net::tcp_connect(host.c_str(), port.c_str());

        string big_data(100000, 'A');
        string msg = "GET /" + big_data + " HTTP/1.0\r\nHost: localhost\r\n\r\n";

        net::send_all(sock.get(), msg.data(), msg.size());
        net::shutdown_send(sock.get());

        string reply;
        char buf[1024];
        int bytes = 0;

        while ((bytes = net::recv_some(sock.get(), buf, sizeof(buf))) > 0) {
            reply.append(buf, bytes);
        }

        cout << "Received bytes: " << reply.size() << endl;
        int end_line = reply.find("\r\n");
        if (end_line != string::npos) {
            cout << "Response: " << reply.substr(0, end_line) << endl;
        }
    } catch (exception& e) {
        cout << "Error: " << e.what() << endl;
    }

    return 0;
}

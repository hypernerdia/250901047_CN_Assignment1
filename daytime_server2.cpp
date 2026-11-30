// daytime_server2.cpp - Tutorial 1 again, now with net.hpp
#include <cstring>
#include <ctime>
#include <iostream>
#include "net.hpp"

using namespace std;

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "1313";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Daytime server on port " << port << endl;

        for (;;) {
            sockaddr_storage peer{};
            sock_len peer_len = sizeof peer;
            net::Socket client(accept(listener.get(),
                                      reinterpret_cast<sockaddr*>(&peer), &peer_len));
            if (!client.valid()) continue;

            cout << "Client "
                 << net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len)
                 << endl;

            tm local = net::local_time(time(nullptr));
            char text[64];
            strftime(text, sizeof text, "%a %b %d %H:%M:%S %Y\r\n", &local);
            net::send_all(client.get(), text, strlen(text));
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

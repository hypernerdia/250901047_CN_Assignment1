# Computer Networks — Assignment 1 (`netlab`)

C++17 TCP socket programming tutorials, multi-user chat system (`select()` server + two-thread client), and server stress/crash test implemented on Kali Linux (`g++`).

## Project Structure
- `net.hpp` — Cross-platform socket wrapper (`Runtime`, `Socket` RAII, `send_all`/`recv_all`, `tcp_listen`/`tcp_connect`, `send_msg`/`recv_msg`).
- `hello.cpp` — Compiler and platform check.
- `daytime_server.cpp` / `daytime_client.cpp` — Daytime protocol server and client (port `1313`).
- `daytime_server2.cpp` / `daytime_client2.cpp` — Daytime server and client refactored with `net.hpp`.
- `echo_server.cpp` / `echo_client.cpp` — TCP line echo server and client (port `7007` / `5000`).
- `web_server.cpp` + `www/` — HTTP/1.0 static file server with URL decoding, path-traversal checks (`400`), `404`, `405`, and `select()` read timeout (port `8080`).
- `frame_server.cpp` / `frame_client.cpp` — Length-prefixed (`uint32_t` network byte order) message framing (port `5001`).
- `thread_server.cpp` — Multi-client `std::thread` echo server with `std::mutex` and `std::atomic` (port `5000`).
- `chat_server.cpp` / `chat_client.cpp` — Multi-user chat server (`select()`, up to 60 clients, `userN` defaults, `/nick`, `/who`, `/quit`, join/leave notices, partial/merged line buffering) and two-thread client (port `6000`).
- `crash_test.cpp` — Oversized HTTP request payload test against `web_server`.

## Build & Run (Linux / `g++`)
```bash
g++ -std=c++17 -Wall -Wextra -o hello hello.cpp
g++ -std=c++17 -Wall -Wextra -o daytime_server daytime_server.cpp
g++ -std=c++17 -Wall -Wextra -o daytime_client daytime_client.cpp
g++ -std=c++17 -Wall -Wextra -o daytime_server2 daytime_server2.cpp
g++ -std=c++17 -Wall -Wextra -o daytime_client2 daytime_client2.cpp
g++ -std=c++17 -Wall -Wextra -o echo_server echo_server.cpp
g++ -std=c++17 -Wall -Wextra -o echo_client echo_client.cpp
g++ -std=c++17 -Wall -Wextra -o web_server web_server.cpp
g++ -std=c++17 -Wall -Wextra -o frame_server frame_server.cpp
g++ -std=c++17 -Wall -Wextra -o frame_client frame_client.cpp
g++ -std=c++17 -Wall -Wextra -pthread -o thread_server thread_server.cpp
g++ -std=c++17 -Wall -Wextra -o chat_server chat_server.cpp
g++ -std=c++17 -Wall -Wextra -pthread -o chat_client chat_client.cpp

// web_server.cpp - Tutorial 5: a small static web server (HTTP/1.0 style)
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "net.hpp"

using namespace std;

constexpr size_t MAX_HEAD = 8192;

static bool wait_readable(socket_t s, int ms) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(s, &set);
    timeval tv{};
    tv.tv_sec = ms / 1000;
    tv.tv_usec = static_cast<long>((ms % 1000) * 1000);
    return select(static_cast<int>(s) + 1, &set, nullptr, nullptr, &tv) > 0;
}

static bool read_head(socket_t s, string& head) {
    head.clear();
    char buf[1024];
    while (head.size() < MAX_HEAD) {
        if (!wait_readable(s, 5000)) return false;
        long long n = net::recv_some(s, buf, sizeof buf);
        if (n <= 0) return false;
        head.append(buf, static_cast<size_t>(n));
        if (head.find("\r\n\r\n") != string::npos ||
            head.find("\n\n") != string::npos) {
            return true;
        }
    }
    return false;
}

static string url_decode(const string& in) {
    string out;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '%' && i + 2 < in.size() &&
            isxdigit(static_cast<unsigned char>(in[i + 1])) &&
            isxdigit(static_cast<unsigned char>(in[i + 2]))) {
            out += static_cast<char>(strtol(in.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            out += in[i];
        }
    }
    return out;
}

static bool make_path(const string& target, const string& root, string& path) {
    string t = url_decode(target.substr(0, target.find('?')));
    if (t.empty() || t[0] != '/') return false;
    if (t.find("..") != string::npos || t.find('\\') != string::npos ||
        t.find('\0') != string::npos) {
        return false;
    }
    if (t.back() == '/') t += "index.html";
    path = root + t;
    return true;
}

static bool ends_with(const string& s, const string& suffix) {
    return s.size() >= suffix.size() &&
           s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

static string mime_type(const string& path) {
    if (ends_with(path, ".html") || ends_with(path, ".htm")) return "text/html; charset=utf-8";
    if (ends_with(path, ".css")) return "text/css";
    if (ends_with(path, ".js")) return "text/javascript";
    if (ends_with(path, ".txt")) return "text/plain; charset=utf-8";
    if (ends_with(path, ".png")) return "image/png";
    if (ends_with(path, ".jpg") || ends_with(path, ".jpeg")) return "image/jpeg";
    if (ends_with(path, ".gif")) return "image/gif";
    if (ends_with(path, ".svg")) return "image/svg+xml";
    if (ends_with(path, ".ico")) return "image/x-icon";
    return "application/octet-stream";
}

static bool read_file(const string& path, string& out) {
    error_code ec;
    if (!filesystem::is_regular_file(path, ec)) return false;
    ifstream in(path, ios::binary);
    if (!in) return false;
    ostringstream buffer;
    buffer << in.rdbuf();
    out = buffer.str();
    return true;
}

static void send_response(socket_t s, int code, const char* reason,
                          const string& type, const string& body, bool head_only) {
    ostringstream head;
    head << "HTTP/1.0 " << code << " " << reason << "\r\n"
         << "Content-Type: " << type << "\r\n"
         << "Content-Length: " << body.size() << "\r\n"
         << "Connection: close\r\n"
         << "\r\n";
    const string h = head.str();
    net::send_all(s, h.data(), h.size());
    if (!head_only) net::send_all(s, body.data(), body.size());
}

static void send_error(socket_t s, int code, const char* reason) {
    const string body = "<html><body><h1>" + to_string(code) + " " + reason + "</h1></body></html>\n";
    send_response(s, code, reason, "text/html", body, false);
}

static int handle_client(socket_t s, const string& root, string& what) {
    string head;
    if (!read_head(s, head)) {
        what = "(no valid request)";
        send_error(s, 400, "Bad Request");
        return 400;
    }

    istringstream first_line(head.substr(0, head.find('\n')));
    string method, target, version;
    first_line >> method >> target >> version;
    what = method + " " + target;

    if (method.empty() || target.empty()) {
        send_error(s, 400, "Bad Request");
        return 400;
    }

    const bool head_only = (method == "HEAD");
    if (method != "GET" && !head_only) {
        send_error(s, 405, "Method Not Allowed");
        return 405;
    }

    string path;
    if (!make_path(target, root, path)) {
        send_error(s, 400, "Bad Request");
        return 400;
    }

    string body;
    if (!read_file(path, body)) {
        send_error(s, 404, "Not Found");
        return 404;
    }

    send_response(s, 200, "OK", mime_type(path), body, head_only);
    return 200;
}

int main(int argc, char** argv) {
    const char* port = (argc > 1) ? argv[1] : "8080";
    const string root = (argc > 2) ? argv[2] : "www";
    try {
        net::Runtime runtime;
        net::Socket listener = net::tcp_listen(port);
        cout << "Web server: http://localhost:" << port
             << "/ (files from the folder \"" << root << "\")" << endl;

        for (;;) {
            sockaddr_storage peer{};
            sock_len peer_len = sizeof peer;
            net::Socket client(accept(listener.get(),
                                      reinterpret_cast<sockaddr*>(&peer), &peer_len));
            if (!client.valid()) continue;

            string who = net::peer_name(reinterpret_cast<sockaddr*>(&peer), peer_len);
            string what;
            int status = handle_client(client.get(), root, what);
            net::shutdown_send(client.get());
            cout << who << " " << what << " -> " << status << endl;
        }
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}

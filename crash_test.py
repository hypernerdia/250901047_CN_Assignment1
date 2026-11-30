import socket
import sys

host = sys.argv[1] if len(sys.argv) > 1 else "127.0.0.1"
port = int(sys.argv[2]) if len(sys.argv) > 2 else 8080

# Send an oversized header / malformed request payload to stress-test web_server
payload = b"GET /" + (b"A" * 20000) + b" HTTP/1.0\r\n" + (b"X-Test: " + b"B" * 20000 + b"\r\n") * 5 + b"\r\n"

try:
    with socket.create_connection((host, port), timeout=3) as s:
        s.sendall(payload)
        resp = s.recv(4096)
        print("Received response bytes:", len(resp))
        print(resp.decode("utf-8", errors="replace")[:300])
except Exception as exc:
    print("Server response/error:", exc)

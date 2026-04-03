"""
EMG ESP32 HTTP Server Simulator
--------------------------------
Mimics the ESP32 firmware behavior on your PC.
Serves GET /state → returns "0" or "1" on port 80.

Controls:
  Press SPACE  → toggle contraction (1) / rest (0)
  Press Q      → quit

Run:  python emg_simulator.py
"""

import threading
import http.server

HOST = "0.0.0.0"
PORT = 80

contraction_state = 0

class StateHandler(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/state":
            self.send_response(200)
            self.send_header("Content-Type", "text/plain")
            self.send_header("Access-Control-Allow-Origin", "*")
            self.end_headers()
            self.wfile.write(str(contraction_state).encode())
        else:
            self.send_response(404)
            self.send_header("Content-Type", "text/plain")
            self.end_headers()
            self.wfile.write(b"Not found")

    # Suppress request logs to keep console clean
    def log_message(self, format, *args):
        pass

def run_server():
    server = http.server.HTTPServer((HOST, PORT), StateHandler)
    server.serve_forever()

if __name__ == "__main__":
    print(f"EMG Simulator running on http://localhost:{PORT}/state")
    print("Press SPACE to toggle contraction | Q to quit\n")
    print(f"State: {contraction_state} (relaxed)")

    thread = threading.Thread(target=run_server, daemon=True)
    thread.start()

    try:
        import msvcrt
        while True:
            if msvcrt.kbhit():
                key = msvcrt.getch()
                if key == b" ":
                    contraction_state = 1 - contraction_state
                    label = "CONTRACTING" if contraction_state else "relaxed"
                    print(f"State: {contraction_state} ({label})")
                elif key in (b"q", b"Q"):
                    break
    except KeyboardInterrupt:
        pass

    print("Simulator stopped.")

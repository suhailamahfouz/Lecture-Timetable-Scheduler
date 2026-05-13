"""
server.py  —  Bridge between the Website and the C++ timetable executable
Run:  python server.py
      then open http://localhost:8000 in your browser
"""

import http.server
import json
import subprocess
import os
import tempfile

PORT = 8000
CPP_BIN = os.path.join(os.path.dirname(__file__), "timetable")

class Handler(http.server.SimpleHTTPRequestHandler):
    def do_OPTIONS(self):
        self.send_response(200)
        self._cors()
        self.end_headers()

    def do_POST(self):
        if self.path != "/schedule":
            self.send_response(404)
            self.end_headers()
            return

        length = int(self.headers.get("Content-Length", 0))
        body   = self.rfile.read(length)

        try:
            # Write input to a temp file and call the C++ binary
            with tempfile.NamedTemporaryFile(suffix=".json", delete=False, mode="wb") as f:
                f.write(body)
                tmp_path = f.name

            result = subprocess.run(
                [CPP_BIN, tmp_path],
                capture_output=True, text=True, timeout=30
            )
            os.unlink(tmp_path)

            if result.returncode != 0:
                raise RuntimeError(result.stderr)

            output = result.stdout.encode()
            self.send_response(200)
            self._cors()
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(output)))
            self.end_headers()
            self.wfile.write(output)

        except Exception as e:
            err = json.dumps({"error": str(e)}).encode()
            self.send_response(500)
            self._cors()
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(err)))
            self.end_headers()
            self.wfile.write(err)

    def _cors(self):
        self.send_header("Access-Control-Allow-Origin",  "*")
        self.send_header("Access-Control-Allow-Methods", "POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")

    def log_message(self, fmt, *args):
        print(f"[server] {fmt % args}")


if __name__ == "__main__":
    if not os.path.exists(CPP_BIN):
        print(f"[!] C++ binary not found at '{CPP_BIN}'")
        print("    Build it first:  g++ -std=c++17 -O2 -o timetable timetable.cpp")
    else:
        print(f"[+] C++ binary: {CPP_BIN}")

    print(f"[+] Serving on http://localhost:{PORT}")
    print("[+] Open index.html in your browser")
    httpd = http.server.HTTPServer(("", PORT), Handler)
    httpd.serve_forever()
